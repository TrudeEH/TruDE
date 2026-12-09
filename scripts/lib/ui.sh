# shellcheck shell=sh
# Shared terminal colors. Resolve this file through each command's real path so
# both repository scripts and the installer's symlinks use the same palette.
_trude_config_home=${XDG_CONFIG_HOME:-"$HOME/.config"}
_trude_theme_env=$_trude_config_home/TruDE/theme.env
_trude_theme_tui_osc=$_trude_config_home/TruDE/theme-tui.osc

THEME_NAME=oled
THEME_BG0=000000
THEME_RAISED=1f1f22
THEME_BORDER=3a3a40
THEME_BORDER_HYPR=ffffff26
THEME_FG=f0f0f2
THEME_FG_MUTED=8e8e96
THEME_ACCENT=ffbe6f
THEME_ACCENT_STRONG=ffa348
THEME_ACCENT_LIGHT=true
THEME_ACCENT_FG=000000
THEME_CRIT=f26d6d
THEME_BG0_RGB='0;0;0'
THEME_RAISED_RGB='31;31;34'
THEME_FG_RGB='240;240;242'
THEME_FG_MUTED_RGB='142;142;150'
THEME_ACCENT_RGB='255;190;111'
THEME_ACCENT_STRONG_RGB='255;163;72'
THEME_ACCENT_FG_RGB='0;0;0'
THEME_CRIT_RGB='242;109;109'

if [ -r "$_trude_theme_env" ]; then
    # shellcheck disable=SC1090
    . "$_trude_theme_env"
fi

if [ -t 1 ] && [ "${TERM:-}" != linux ] && [ -r "$_trude_theme_tui_osc" ]; then
    cat "$_trude_theme_tui_osc"
fi

_trude_accent_text=black
if [ "$THEME_ACCENT_LIGHT" = false ]; then
    _trude_accent_text=white
fi

export NEWT_COLORS="root=white,black
border=white,black
window=white,black
shadow=black,black
title=yellow,black
button=$_trude_accent_text,yellow
actbutton=$_trude_accent_text,brown
compactbutton=white,black
checkbox=white,black
actcheckbox=$_trude_accent_text,yellow
entry=white,black
label=white,black
listbox=white,black
actlistbox=$_trude_accent_text,yellow
sellistbox=white,black
actsellistbox=$_trude_accent_text,yellow
textbox=white,black
acttextbox=$_trude_accent_text,yellow
emptyscale=white,black
fullscale=$_trude_accent_text,yellow
helpline=white,black
roottext=white,black"

tui_fzf() {
    fzf --color="bg:#$THEME_BG0,bg+:#$THEME_RAISED,fg:#$THEME_FG,fg+:#ffffff,hl:#$THEME_ACCENT,hl+:#$THEME_ACCENT_STRONG,prompt:#$THEME_ACCENT,pointer:#$THEME_ACCENT,marker:#$THEME_ACCENT,border:#$THEME_BORDER,label:#$THEME_FG_MUTED,info:#$THEME_FG_MUTED,spinner:#$THEME_ACCENT,header:#$THEME_FG_MUTED" "$@"
}

# Input: routing source, identifier, name, display source, detail, icon (TSV).
# Output keeps routing fields intact and adds one space-aligned display field.
# Do not put tabs inside the display: fzf expands them to tab stops, which can
# consume the space reserved for the last column.
tui_item_columns() {
    terminal_columns=$(tput cols 2>/dev/null || printf '80')
    case $terminal_columns in
        ''|*[!0-9]*) terminal_columns=80 ;;
    esac
    awk -F '\t' -v columns="$terminal_columns" -v detail_limit="${1:-0}" \
        -v accent_rgb="$THEME_ACCENT_RGB" \
        -v primary_rgb="$THEME_FG_RGB" \
        -v muted_rgb="$THEME_FG_MUTED_RGB" '
        BEGIN {
            accent = "\033[38;2;" accent_rgb "m"
            primary = "\033[38;2;" primary_rgb "m"
            muted = "\033[38;2;" muted_rgb "m"
            reset = "\033[0m"
        }
        function shorten(value, width) {
            if (length(value) <= width) return value
            if (width <= 3) return substr(value, 1, width)
            return substr(value, 1, width - 3) "..."
        }
        {
            rows[NR] = $0
            if (length($3) > name_width) name_width = length($3)
            if (length($4) > source_width) source_width = length($4)
            if (length($5) > detail_width) detail_width = length($5)
        }
        END {
            # Reserve border, pointer, icon, column gaps and a safety margin.
            available = columns - 14
            if (detail_limit > 0 && detail_width > detail_limit) detail_width = detail_limit
            if (source_width + detail_width + 8 > available) {
                detail_width = int(available / 3)
                source_width = int(available / 3)
            }
            if (detail_width < 1) detail_width = 1
            if (source_width < 1) source_width = 1
            max_name_width = available - source_width - detail_width
            if (max_name_width < 1) max_name_width = 1
            if (name_width > max_name_width) name_width = max_name_width
            for (row = 1; row <= NR; row++) {
                split(rows[row], item, "\t")
                printf "%s\t%s\t%s%s  %-*s%s  %s%-*s%s  %s%s%s\n", \
                    item[1], item[2], accent, item[6], source_width, shorten(item[4], source_width), reset, \
                    primary, name_width, shorten(item[3], name_width), reset, \
                    muted, shorten(item[5], detail_width), reset
            }
        }
    '
}
