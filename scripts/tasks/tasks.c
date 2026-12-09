/* Tasks: native UI and backend. Terminal controls from stored data are removed. */
#include "backend.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <signal.h>
#include <ctype.h>
#include <time.h>

#define MAX 8192
#define TEXT 4096
static char BG[64] = "\033[48;2;0;0;0m\033[38;2;240;240;242m";
static char RAISED[64] = "\033[48;2;31;31;34m\033[38;2;240;240;242m";
static char ACCENT[64] = "\033[48;2;255;190;111m\033[38;2;0;0;0m";
static char MUTED[32] = "\033[38;2;142;142;150m";
static char BORDER_ACTIVE[32] = "\033[38;2;255;190;111m";
static void load_theme(void) {
    char path[1024]; const char *cfg = getenv("XDG_CONFIG_HOME"), *home = getenv("HOME");
    if (cfg && *cfg) snprintf(path, sizeof path, "%s/TruDE/theme.env", cfg);
    else if (home && *home) snprintf(path, sizeof path, "%s/.config/TruDE/theme.env", home);
    else return;
    FILE *f = fopen(path, "r"); if (!f) return;
    char bg0[24]="0;0;0", raised[24]="31;31;34", fg[24]="240;240;242", muted[24]="142;142;150", acc[24]="255;190;111", acc_fg[24]="0;0;0";
    char line[256];
    while (fgets(line, sizeof line, f)) {
        char *eq = strchr(line, '='); if (!eq) continue; *eq = 0; char *val = eq + 1;
        val[strcspn(val, "\r\n")] = 0;
        size_t len = strlen(val);
        if (len >= 2 && (val[0] == '\'' || val[0] == '"') && val[len - 1] == val[0]) { val[len - 1] = 0; val++; }
        if (!strcmp(line, "THEME_BG0_RGB")) snprintf(bg0, sizeof bg0, "%s", val);
        else if (!strcmp(line, "THEME_RAISED_RGB")) snprintf(raised, sizeof raised, "%s", val);
        else if (!strcmp(line, "THEME_FG_RGB")) snprintf(fg, sizeof fg, "%s", val);
        else if (!strcmp(line, "THEME_FG_MUTED_RGB")) snprintf(muted, sizeof muted, "%s", val);
        else if (!strcmp(line, "THEME_ACCENT_RGB")) snprintf(acc, sizeof acc, "%s", val);
        else if (!strcmp(line, "THEME_ACCENT_FG_RGB")) snprintf(acc_fg, sizeof acc_fg, "%s", val);
    }
    fclose(f);
    snprintf(BG, sizeof BG, "\033[48;2;%sm\033[38;2;%sm", bg0, fg);
    snprintf(RAISED, sizeof RAISED, "\033[48;2;%sm\033[38;2;%sm", raised, fg);
    snprintf(ACCENT, sizeof ACCENT, "\033[48;2;%sm\033[38;2;%sm", acc, acc_fg);
    snprintf(MUTED, sizeof MUTED, "\033[38;2;%sm", muted);
    snprintf(BORDER_ACTIVE, sizeof BORDER_ACTIVE, "\033[38;2;%sm", acc);
}
typedef struct { char *id, *name; } Project;
typedef struct { char *id, *project, *title, *description, *due, *labels, *date; int priority,done; } Task;
/* Project and task strings point into the last decoded snapshot. */
static char *snapshot;
static Project projects[MAX]; static Task tasks[MAX];
static int np,nt,visible[MAX],nv,project,selected,focus=1,completed,offset,poffset,view,nav;
static const char *views[]={"All Tasks","Today","Upcoming","Completed"};
static int sync_busy,sync_redraw;
static time_t next_sync;
static int rows=34,cols=110; static char backend[16],status[TEXT]="",search[TEXT];
static struct termios original; static volatile sig_atomic_t stopped;
static void copy(char *to,const char *from,size_t n) { size_t length=strnlen(from,n-1);memcpy(to,from,length);to[length]=0; }
static void restore(void) { tcsetattr(0,TCSAFLUSH,&original); printf("\033[?1000l\033[?1006l\033[?25h\033[0m\033[?1049l"); fflush(stdout); }
static void stop(int sig) { (void)sig; stopped=1; }
static void at(int y,int x) { printf("\033[%d;%dH",y,x); }
/* Count UTF-8 characters without cutting byte sequences. Controls are spaces. */
static void text(const char *s,int width) {
    int used=0;
    for (size_t i=0;s[i] && used<width;) {
        unsigned char c=(unsigned char)s[i];
        int bytes=c<128?1:(c<224?2:(c<240?3:4));
        if(c<32 || c==127) { putchar(' '); i++; }
        else { for(int j=0;j<bytes && s[i];j++) putchar(s[i++]); }
        used++;
    }
    while(used++<width) putchar(' ');
}
static void line(int y,int x,const char *s,int w,const char *color) { at(y,x); fputs(color,stdout); text(s,w); fputs(BG,stdout); }
/* Frames share the Agent-style labeled border; active focus uses orange. */
static void frame(int y,int x,int w,int h,const char *title,int active,int clear) {
    const char *border=active?BORDER_ACTIVE:MUTED;
    if(w<4 || h<3)return;
    if(clear)for(int j=1;j<h-1;j++)line(y+j,x+1,"",w-2,BG);
    at(y,x);fputs(BG,stdout);fputs(border,stdout);fputs("┌",stdout);
    for(int i=0;i<w-2;i++)fputs("─",stdout);
    fputs("┐",stdout);
    for(int j=1;j<h-1;j++) {
        at(y+j,x);fputs(border,stdout);fputs("│",stdout);
        at(y+j,x+w-1);fputs("│",stdout);
    }
    at(y+h-1,x);fputs(border,stdout);fputs("└",stdout);
    for(int i=0;i<w-2;i++)fputs("─",stdout);
    fputs("┘",stdout);
    at(y,x+2);fputs(BG,stdout);fputs(border,stdout);putchar(' ');
    int title_width=(int)strlen(title);if(title_width>w-7)title_width=w-7;
    text(title,title_width);putchar(' ');fputs(BG,stdout);
}
static int run(char **args,const char *input,char **result) {
    return backend_dispatch(args,input,result);
}
static int call(char **args,const char *input) {
    char *output=NULL; copy(status,"Working...",sizeof status);
    line(rows-1,1,status,cols,RAISED);fflush(stdout);
    int code=run(args,input,&output);
    copy(status,code? (output && *output?output:"Operation failed") : "Saved",sizeof status);
    free(output);
    return code;
}
static void decode(char *s) {
    char *d=s;
    while(*s) { if(*s=='\\' && s[1]) { s++; *d++=*s=='n'?'\n':*s=='t'?'\t':*s=='r'?'\r':*s;s++; } else *d++=*s++; }
    *d=0;
}
static void today_date(char *date,size_t n) {
    time_t now=time(NULL);struct tm tm;localtime_r(&now,&tm);strftime(date,n,"%Y-%m-%d",&tm);
}
static int dated(const Task *t) {
    const char *d=t->date;
    if(strlen(d)<10 || d[4]!='-' || d[7]!='-')return 0;
    for(int i=0;i<10;i++)if(i!=4 && i!=7 && !isdigit((unsigned char)d[i]))return 0;
    return 1;
}
static void filter(void) {
    char today[32];today_date(today,sizeof today);nv=0;
    for(int i=0;i<nt;i++) {
        Task *t=&tasks[i];
        if(project && strcmp(t->project,projects[project-1].id))continue;
        if(!project && view==3) {if(!t->done)continue;}
        else if(t->done && !completed)continue;
        if(!project && (view==1 || view==2)) {
            if(t->done || !dated(t))continue;
            int cmp=strncmp(t->date,today,10);
            if((view==1 && cmp>0) || (view==2 && cmp<=0))continue;
        }
        if(*search && !strstr(t->title,search) && !strstr(t->description,search) && !strstr(t->labels,search))continue;
        visible[nv++]=i;
    }
    if(selected>=nv)selected=nv?nv-1:0;
    if(selected<0)selected=0;
}
static void select_nav(int index) {
    nav=index;project=index>=4?index-3:0;
    if(!project)view=index;
    selected=offset=0;
}
static void header(int loading) {
    char heading[TEXT];snprintf(heading,sizeof heading," Tasks   /   %s",backend);
    line(1,1,heading,cols,RAISED);
    if(loading && cols>=12)line(1,cols-10,"Loading...",10,RAISED);
}
static int refresh(void) {
    char *args[]={"tasks","snapshot",backend,NULL},*output=NULL;
    status[0]=0;header(1);fflush(stdout);
    if(run(args,NULL,&output)) { copy(status,output?output:"Connection failed",sizeof status);free(output);
    return 1; }
    char current[128]="",taskid[128]="";
    if(project && project<=np)copy(current,projects[project-1].id,sizeof current);
    if(nv && selected<nv)copy(taskid,tasks[visible[selected]].id,sizeof taskid);
    free(snapshot);
    snapshot=output;
    np=nt=0;
    char *save=NULL;
    for(char *row=strtok_r(output,"\n",&save);row;row=strtok_r(NULL,"\n",&save)) {
        char *fields[11];int nf=0; fields[nf++]=row;
        for(char *p=row;*p && nf<11;p++) if(*p=='\t') { *p=0;fields[nf++]=p+1; }
        for(int i=0;i<nf;i++)decode(fields[i]);
        if(nf==3 && !strcmp(fields[0],"P") && np<MAX) { projects[np++]=(Project){.id=fields[1], .name=fields[2]}; }
        if(nf==10 && !strcmp(fields[0],"T") && nt<MAX) {
            tasks[nt++]=(Task){.id=fields[1], .project=fields[2], .title=fields[3],
                .description=fields[4], .due=fields[5], .labels=fields[6],
                .priority=atoi(fields[7]), .done=atoi(fields[8]), .date=fields[9]};
        }
    }
    project=0;
    for(int i=0;i<np;i++)if(!strcmp(current,projects[i].id))project=i+1;
    nav=project?project+3:view;
    filter();for(int i=0;i<nv;i++)if(!strcmp(taskid,tasks[visible[i]].id))selected=i;
    status[0]=0;
    if(!strcmp(backend,"todoist") && !sync_redraw){backend_sync_start();sync_busy=1;next_sync=time(NULL)+30;}
    return 0;
}
static void size(void) { struct winsize ws; if(!ioctl(0,TIOCGWINSZ,&ws) && ws.ws_row && ws.ws_col) {rows=ws.ws_row;cols=ws.ws_col;} }
static int list_height(void) { return rows-11-(*status?1:0); }
static void draw(void) {
    size();printf("%s\033[2J",BG);
    if(cols<70 || rows<22) {line(1,1,"Tasks needs a window at least 70 columns by 22 rows.",cols,BG);fflush(stdout);return;}
    int sidebar=24,h=list_height();
    char heading[TEXT];header(sync_busy && !strcmp(backend,"todoist"));
    frame(3,1,24,6,"Tasks",focus==0 && nav<4,0);
    for(int i=0;i<4;i++)line(4+i,2,views[i],22,nav==i?ACCENT:BG);
    int ph=h-6;
    frame(9,1,24,ph+2,"Projects",focus==0 && nav>=4,0);
    int pi=project?project-1:0;
    if(pi<poffset)poffset=pi;
    if(pi>=poffset+ph)poffset=pi-ph+1;
    for(int j=0;j<ph && j+poffset<np;j++) {
        int i=j+poffset;line(10+j,2,projects[i].name,22,project==i+1?ACCENT:BG);
    }
    snprintf(heading,sizeof heading,"%.4000s  (%d)%s",project?projects[project-1].name:views[view],nv,completed && view!=3?" · including completed":"");
    frame(3,25,cols-25,h+2,heading,focus==1,0);
    if(selected<offset)offset=selected;
    if(selected>=offset+h)offset=selected-h+1;
    for(int j=0;j<h && j+offset<nv;j++) {
        Task *t=&tasks[visible[j+offset]];char prefix[32];snprintf(prefix,sizeof prefix," %s P%d ",t->done?"[x]":"[ ]",t->priority);
        at(4+j,sidebar+2);fputs(j+offset==selected?RAISED:BG,stdout);text(prefix,9);text(t->title,cols-sidebar-12);fputs(BG,stdout);
    }
    if(!nv)line(5,sidebar+3,!project && view==3 && !strcmp(backend,"todoist")?
        "Todoist completed history is not loaded.":!np && !strcmp(backend,"todoist")?"No cached projects yet. Connect once to load Todoist.":"No tasks here. Press a to add a task.",cols-sidebar-4,MUTED);
    int details=rows-6-(*status?1:0);
    frame(details,1,cols-1,5,"Details",0,0);
    if(nv) {
        Task *t=&tasks[visible[selected]];line(details+1,2,t->title,cols-3,BG);
        if(*t->labels)snprintf(heading,sizeof heading,"Due: %.1000s   Labels: %.1000s",*t->due?t->due:"None",t->labels);
        else snprintf(heading,sizeof heading,"Due: %.1000s",*t->due?t->due:"None");
        line(details+2,2,heading,cols-3,MUTED);
        line(details+3,2,t->description,cols-3,BG);
    }

    int footer=rows-1-(*status?1:0);
    line(footer,1," Tab pane | arrows navigate | a add | e edit | Space complete | / search",cols,RAISED);
    line(footer+1,1," n project | F2 rename | d delete | v completed | b backend | r refresh | q quit",cols-1,RAISED);
    if(*status)line(rows,1,status,cols-1,MUTED);
    fflush(stdout);
}
enum { UP=1000,DOWN,LEFT,RIGHT,ESC,TAB,ENTER,BACK,CLICK,WHEELUP,WHEELDOWN,F2 };
static int mx,my;
static int byte(int timeout) { fd_set f;FD_ZERO(&f);FD_SET(0,&f);struct timeval t={timeout/1000,(timeout%1000)*1000};
    if(select(1,&f,NULL,NULL,&t)<=0)return -1;
    unsigned char c;
    return read(0,&c,1)==1?c:-1; }
static int key(void) {
    int c=byte(150);
    if(c<0)return -1;
    if(c==27) {
        int n=byte(40);
    if(n<0)return ESC;
        char sequence[80];int len=0;sequence[len++]=(char)n;
        while(len<79) {n=byte(40);
    if(n<0)break;
        sequence[len++]=(char)n;
    if(isalpha(n)||n=='~')break;}sequence[len]=0;
        if(!strcmp(sequence,"[A"))return UP;
    if(!strcmp(sequence,"[B"))return DOWN;
        if(!strcmp(sequence,"[C"))return RIGHT;
    if(!strcmp(sequence,"[D"))return LEFT;
        if(!strcmp(sequence,"OQ") || !strcmp(sequence,"[12~"))return F2;
        int button;char end;
        if(sscanf(sequence,"[<%d;%d;%d%c",&button,&mx,&my,&end)==4 && end=='M') {
            if(button==64)return WHEELUP;
    if(button==65)return WHEELDOWN;
    if(button==0)return CLICK;
        }
        return -1;
    }
    if(c==9)return TAB;
    if(c==10 || c==13)return ENTER;
    if(c==127 || c==8)return BACK;
    return c;
}
/* Single modal form: all fields visible, no nested selectors. */
static int form(const char *title,char **fields,const char **labels,int count,int secret, size_t *capacities) {
    int field=0;
    while(!stopped) {
        draw();
        int height=count*2+6,width=cols-8;
        if(width>96)width=96;
        int left=(cols-width)/2+1,top=(rows-height)/2+1;
        if(top<2)top=2;
        frame(top,left,width,height,title,1,1);
        int x=left+2,y=top,w=width-4;
        for(int i=0;i<count;i++) {
            line(y+2+i*2,x,labels[i],w,MUTED);
            const char *value=secret?"[hidden]":fields[i];
            if(count==6 && i==5) {int p=atoi(fields[i])-1;if(p>=0 && p<np)value=projects[p].name;}
            line(y+3+i*2,x,value,w,i==field?RAISED:BG);
        }
        line(y+4+count*2,x,"Tab / arrows: field   Enter: save   Esc: cancel   Ctrl-u: clear",w,RAISED);
        fflush(stdout);int k;
        do {k=key();} while(k<0 && !stopped);
        if(k==ESC)return 0;
    if(k==ENTER)return 1;
        if(k==TAB || k==DOWN)field=(field+1)%count;
        else if(k==UP)field=(field+count-1)%count;
        else if(k==CLICK) {int f=(my-y-3)/2;
    if(my>=y+3 && f<count)field=f;}
        else if(count==6 && field==5) {
            int p=atoi(fields[5])-1;
            if(k==LEFT)p=(p+np-1)%np;
            else if(k==RIGHT)p=(p+1)%np;
            snprintf(fields[5],capacities[5],"%d",p+1);
        }
        else if(k==21)fields[field][0]=0;
        else if(k==BACK) {size_t n=strlen(fields[field]);
            if(n) {
                n--;
                while(n && ((unsigned char)fields[field][n]&192)==128)n--;
                fields[field][n]=0;
            }
        }
        else if(k>=32 && k<256) {size_t n=strlen(fields[field]);
            if (capacities && n+2 > capacities[field]) {
                size_t capacity=capacities[field]*2;
                char *value=realloc(fields[field],capacity);
                if (!value) { copy(status,"Cannot grow editor field",sizeof status); return 0; }
                fields[field]=value;
                capacities[field]=capacity;
            }
            if (capacities || n<TEXT-1) { fields[field][n]=(char)k; fields[field][n+1]=0; }
        }
    }
    return 0;
}
/* Short prompts use a caller-owned buffer. Task fields grow as needed. */
static int prompt(const char *title,char value[TEXT],const char *label,int secret) {
    return form(title,&value,&label,1,secret,NULL);
}
static int confirm(const char *message) {
    char answer[TEXT]="";
    return prompt(message,answer,"Type yes to confirm permanent deletion",0) && !strcmp(answer,"yes");
}
static void edit(int existing) {
    if(!np) {copy(status,"No projects loaded. Refresh or change backend first.",TEXT);return;}
    if(existing && !nv)return;
    Task *task=existing?&tasks[visible[selected]]:NULL;
    int p=project?project-1:0;
    if (task) for (int i=0;i<np;i++) if (!strcmp(task->project,projects[i].id)) p=i;
    char priority_text[16],project_text[16];
    snprintf(priority_text,sizeof priority_text,"%d",task?task->priority:4);
    snprintf(project_text,sizeof project_text,"%d",p+1);
    const char *initial[]={task?task->title:"", task?task->description:"", task?task->due:"",
                           task?task->labels:"", priority_text, project_text};
    const char *labels[]={"Title","Description","Due: YYYY-MM-DD HH:MM [every day/week/month/year]",
                          "Labels (comma-separated)","Priority (1 highest, 4 lowest)","Project (Left / Right to choose)"};
    char *fields[6]={0};
    size_t capacities[6];
    for (int i=0;i<6;i++) {
        capacities[i]=strlen(initial[i])+16;
        fields[i]=malloc(capacities[i]);
        if (!fields[i]) { copy(status,"Cannot open task editor",sizeof status); goto done; }
        strcpy(fields[i],initial[i]);
    }
    while(form(existing?"Edit task":"New task",fields,labels,6,0,capacities)) {
        int priority=atoi(fields[4]),proj=atoi(fields[5]);
        if(!*fields[0] || priority<1 || priority>4 || proj<1 || proj>np) {copy(status,"Title, priority 1-4 and a valid project number are required",TEXT);continue;}
        char *changes[6];
        int changed=0;
        for (int i=0;i<6;i++) {
            changes[i]=(!existing || strcmp(initial[i],fields[i])) ? fields[i] : NULL;
            if (changes[i]) changed=1;
        }
        if (changed) {
            char *args[]={"tasks","save",backend,task?task->id:"",fields[0],changes[1],
                          changes[5]?projects[proj-1].id:NULL,changes[2],changes[3],changes[4]};
            if (!existing && !*fields[2]) args[7]=NULL;
            if (!call(args,NULL)) refresh();
        }
        break;
    }
done:
    for (int i=0;i<6;i++) free(fields[i]);
}
static int setup(void) {
    const char *override=getenv("TASKS_BACKEND");
    if(override && (!strcmp(override,"local") || !strcmp(override,"todoist"))) {copy(backend,override,sizeof backend);return 1;}
    char *args[]={"tasks","preference",NULL},*out=NULL;
    run(args,NULL,&out);
    if(out){out[strcspn(out,"\r\n")]=0;copy(backend,out,sizeof backend);}free(out);
    return !strcmp(backend,"local") || !strcmp(backend,"todoist");
}
static int backend_picker(void) {
    int choice=!strcmp(backend,"todoist");
    while(!stopped) {
        draw();
        int width=cols-8;if(width>96)width=96;
        int left=(cols-width)/2+1,top=(rows-10)/2+1;
        frame(top,left,width,10,"Tasks settings",1,1);
        line(top+2,left+2,"Choose where Tasks stores your tasks",width-4,MUTED);
        line(top+4,left+2,"Local    — tasks on this computer",width-4,choice==0?ACCENT:BG);
        line(top+5,left+2,"Todoist  — tasks in your Todoist account",width-4,choice==1?ACCENT:BG);
        line(top+8,left+2,"Arrows / Tab: choose   Enter: apply   Esc: cancel",width-4,RAISED);
        fflush(stdout);
        int k=key();
        if(k==ESC || k==3)return -1;
        if(k==ENTER)return choice;
        if(k==UP || k==DOWN || k==LEFT || k==RIGHT || k==TAB || k==' ')choice=!choice;
        else if(k==CLICK && mx>=left+2 && mx<left+width-2 && (my==top+4 || my==top+5)) {
            return my==top+5;
        }
    }
    return -1;
}
static void choose_backend(void) {
    int choice=backend_picker();if(choice<0)return;
    const char *next=choice?"todoist":"local";
    if(choice) {
        char token[TEXT]="";
        const char *label="API token: paste to connect; leave empty to use the saved token";
        if(!prompt("Connect Todoist — token saved privately on this computer",token,label,1))return;
        if(*token) {
            char *args[]={"tasks","token",NULL};
            int failed=call(args,token);memset(token,0,sizeof token);
            if(failed)return;
        }
    }
    char *args[]={"tasks","configure",(char *)next,NULL};
    if(call(args,NULL))return;
    copy(backend,next,sizeof backend);
    np=nt=nv=project=selected=offset=poffset=view=nav=0;
    search[0]=0;completed=0;
    refresh();
}
int main(int argc,char **argv) {
    if(backend_init())return 1;
    if(argc==2 && !strcmp(argv[1],"--notifications"))return backend_notifications();
    int first=1;
    const char *mode=getenv("TASKS_BACKEND");
    if(argc>1 && (!strcmp(argv[1],"--local") || !strcmp(argv[1],"--todoist"))) {
        mode=argv[1]+2;setenv("TASKS_BACKEND",mode,1);first++;
    }
    if(argc>first && (!strcmp(argv[first],"--help") || !strcmp(argv[first],"-h"))) {
        puts("Tasks [--local | --todoist] [list | projects | add JSON | edit ID JSON | complete ID | reopen ID | project-add NAME | sync]\nLaunch without commands for the interface. Tab switches panes; b selects backend.");return 0;
    }
    if(mode && strcmp(mode,"local") && strcmp(mode,"todoist")){fprintf(stderr,"Invalid backend\n");return 1;}
    if(argc>first)return backend_cli(mode?mode:"local",argc-first,argv+first);
    if(!isatty(0) || !isatty(1)){fprintf(stderr,"Tasks needs an interactive terminal.\n");return 1;}
    if(tcgetattr(0,&original))return 1;
    struct termios raw=original;raw.c_lflag&=(tcflag_t)~(ICANON|ECHO|ISIG);raw.c_iflag&=(tcflag_t)~(IXON|ICRNL);raw.c_cc[VMIN]=0;raw.c_cc[VTIME]=0;
    if(tcsetattr(0,TCSAFLUSH,&raw))return 1;
    load_theme();
    atexit(restore);signal(SIGTERM,stop);signal(SIGHUP,stop);signal(SIGINT,stop);signal(SIGPIPE,SIG_IGN);
    printf("\033[?1049h\033[?25l\033[?1000h\033[?1006h");size();
    if(!setup())choose_backend();else refresh();
    if(!*backend) {
        copy(backend,"local",sizeof backend);
        char *args[]={"tasks","configure",backend,NULL};call(args,NULL);refresh();
    }
    while(!stopped) {
        filter();draw();int k;
        do {
            k=key();
            if(!strcmp(backend,"todoist")) {
                char message[TEXT]="";int state=backend_sync_poll(message,sizeof message);
                sync_busy=state==1;
                if(state==2){sync_redraw=1;refresh();sync_redraw=0;copy(status,message,sizeof status);draw();}
                if(!sync_busy && time(NULL)>=next_sync){backend_sync_start();sync_busy=1;next_sync=time(NULL)+30;draw();}
            }
            int previous_rows=rows,previous_cols=cols;size();
            if(rows!=previous_rows || cols!=previous_cols)draw();
        } while(k<0 && !stopped);
        if(k=='q' || k==3)break;
        if(cols<70 || rows<22)continue;
        if(k==TAB || k==LEFT || k==RIGHT)focus=!focus;
        else if(k==UP || k==DOWN || k==WHEELUP || k==WHEELDOWN) {
            int delta=(k==UP || k==WHEELUP)?-1:1;
            if(focus) {selected+=delta;
    if(selected<0)selected=0;
    if(selected>=nv)selected=nv?nv-1:0;}
            else {
                int next=nav+delta;if(next<0)next=0;if(next>np+3)next=np+3;
                select_nav(next);
            }
        } else if(k==CLICK) {
            int h=list_height();
            if(mx<=24) {
                if(my>=4 && my<=7) {select_nav(my-4);focus=0;}
                else if(my>=10 && my<4+h) {
                    int p=my-10+poffset;
                    if(p<np) {select_nav(p+4);focus=0;}
                }
            }
            else if(my>=4 && my<4+h) {int s=my-4+offset;
    if(s<nv){selected=s;focus=1;}if(mx>=26 && mx<=30 && s<nv)k=' ';}
        }
        if(k=='a')edit(0);
        else if(k=='e' || k==ENTER)edit(1);
        else if(k==' ' && nv) {Task *t=&tasks[visible[selected]];char *a[]={"tasks","complete",backend,t->id,t->done?"false":"true",NULL};
    if(!call(a,NULL))refresh();
    }
        else if(k=='v') {completed=!completed;copy(status,!strcmp(backend,"todoist")?"Todoist returns active tasks only":"Completed visibility changed",TEXT);}
        else if(k=='r')refresh();
        else if(k=='b')choose_backend();
        else if(k=='/') {
            char query[TEXT];
            copy(query,search,sizeof query);
            if (prompt("Search",query,"Search titles, descriptions and labels (Ctrl-u clears)",0)) {
                copy(search,query,sizeof search);
                selected=offset=0;
            }
        }
        else if(k==ESC)search[0]=0;
        else if(k=='n' || (k==F2 && project)) {
            char *name=strdup(k==F2?projects[project-1].name:"");
            if (!name) { copy(status,"Cannot open project editor",sizeof status); continue; }
            size_t capacity=strlen(name)+1;
            const char *label="Project name";
            if (form(k==F2?"Rename project":"New project",&name,&label,1,0,&capacity) && *name) {
                char *args[]={"tasks","project-save",backend,k==F2?projects[project-1].id:"",name,NULL};
                if (!call(args,NULL)) refresh();
            }
            free(name);
        } else if(k=='d') {
            if(!focus && project && confirm(!strcmp(backend,"todoist")?"Delete project AND its tasks permanently?":"Delete project? Tasks will move to Inbox.")) {
                char *a[]={"tasks","project-delete",backend,projects[project-1].id,NULL};
    if(!call(a,NULL)){project=0;refresh();}
            } else if(focus && nv && confirm("Delete selected task permanently?")) {char *a[]={"tasks","delete",backend,tasks[visible[selected]].id,NULL};
    if(!call(a,NULL))refresh();
    }
        }
    }
    return 0;
}
