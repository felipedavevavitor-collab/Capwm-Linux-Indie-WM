/* config.h - configuração do capwm. Depois de editar: sudo make install, e Super+Shift+R */
#define MOD        Mod4Mask          /* tecla Win */
#define BAR_H      26                /* altura da barra superior */
#define GAP        4                 /* espaço entre janelas */
#define BORDER     2
#define NWS        9                 /* áreas de trabalho */
#define FONT       "sans-serif:size=10"
#define COL_BG     "#1e1e1e"
#define COL_FG     "#eeeeee"
#define COL_ACCENT "#3584e4"         /* azul do GNOME */
#define COL_DIM    "#3a3a3a"

/* usa $TERMINAL; se não existir, o primeiro terminal instalado */
static const char *TERM_CMD =
  "for t in \"$TERMINAL\" st alacritty kitty konsole gnome-terminal xfce4-terminal xterm; do "
  "command -v \"$t\" >/dev/null 2>&1 && exec \"$t\"; done";
static const char *MENU_CMD = "rofi -show drun";

static const Key keys[] = {
  /* modificadores      tecla      ação           argumento */
  { MOD|ShiftMask,      XK_q,      closewin,      0 },
  { MOD,                XK_Return, spawn_term,    0 },
  { MOD,                XK_r,      spawn_menu,    0 },
  { MOD,                XK_Left,   focusstep,    -1 },
  { MOD,                XK_Up,     focusstep,    -1 },
  { MOD,                XK_Right,  focusstep,     1 },
  { MOD,                XK_Down,   focusstep,     1 },
  { MOD|ShiftMask,      XK_Left,   movestep,     -1 },
  { MOD|ShiftMask,      XK_Up,     movestep,     -1 },
  { MOD|ShiftMask,      XK_Right,  movestep,      1 },
  { MOD|ShiftMask,      XK_Down,   movestep,      1 },
  { MOD|ControlMask,    XK_Left,   resizemaster, -5 },
  { MOD|ControlMask,    XK_Right,  resizemaster,  5 },
  { MOD,                XK_h,      setlayout,     0 },  /* lado a lado */
  { MOD,                XK_v,      setlayout,     1 },  /* empilhado */
  { MOD,                XK_w,      setlayout,     2 },  /* uma por vez */
  { MOD,                XK_f,      fullscreen,    0 },
  { MOD|ShiftMask,      XK_space,  togglefloat,   0 },
  { MOD|ShiftMask,      XK_r,      restart,       0 },
  { MOD|ShiftMask,      XK_e,      quit,          0 },
};
