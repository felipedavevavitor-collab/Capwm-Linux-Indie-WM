/* capwm - window manager mínimo com mosaico (X11/Xlib). */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <X11/cursorfont.h>
#include <X11/Xft/Xft.h>
#include <locale.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>

typedef struct Client Client;
struct Client {
  Window win;
  int x, y, w, h;          /* geometria quando flutuante */
  int ws, floating, full;
  Client *next;
};
typedef struct { unsigned mod; KeySym sym; void (*fn)(int); int arg; } Key;

static void closewin(int), spawn_term(int), spawn_menu(int), focusstep(int), movestep(int),
  resizemaster(int), setlayout(int), fullscreen(int), togglefloat(int), restart(int), quit(int);
#include "config.h"
#define NKEYS (sizeof keys / sizeof *keys)

enum { WM_PROTOCOLS, WM_DELETE, WM_TAKE_FOCUS, WM_STATE, NET_SUPPORTED, NET_CHECK, NET_NAME,
  NET_ACTIVE, NET_CLIENTS, NET_STATE, NET_FULL, NET_TYPE, NET_DIALOG, NET_DOCK, NET_DESKTOP,
  NET_NDESKTOPS, NET_WMDESKTOP, UTF8, NATOMS };
static char *atom_names[NATOMS] = { "WM_PROTOCOLS", "WM_DELETE_WINDOW", "WM_TAKE_FOCUS", "WM_STATE",
  "_NET_SUPPORTED", "_NET_SUPPORTING_WM_CHECK", "_NET_WM_NAME", "_NET_ACTIVE_WINDOW",
  "_NET_CLIENT_LIST", "_NET_WM_STATE", "_NET_WM_STATE_FULLSCREEN", "_NET_WM_WINDOW_TYPE",
  "_NET_WM_WINDOW_TYPE_DIALOG", "_NET_WM_WINDOW_TYPE_DOCK", "_NET_CURRENT_DESKTOP",
  "_NET_NUMBER_OF_DESKTOPS", "_NET_WM_DESKTOP", "UTF8_STRING" };

static Display *dpy;
static Window root, bar;
static int scr, sw, sh, running = 1, do_restart, curws;
static Atom atom[NATOMS];
static Client *clients, *sel[NWS];
static int layout[NWS], master[NWS];
static XftDraw *draw;
static XftFont *font;
static XftColor cbg, cfg, caccent, cdim;

static int xerror(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; } /* janelas somem a qualquer momento */
static int xerror_start(Display *d, XErrorEvent *e) {
  (void)d; (void)e;
  fputs("capwm: outro window manager já está rodando\n", stderr);
  exit(1);
}

static Client *find(Window w) {
  Client *c;
  for (c = clients; c && c->win != w; c = c->next);
  return c;
}

static void setcard(Window w, Atom a, long v) {
  XChangeProperty(dpy, w, a, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&v, 1);
}

static Atom getatom(Window w, Atom prop) {
  Atom type, ret = None;
  int fmt;
  unsigned long n, left;
  unsigned char *p = NULL;
  if (XGetWindowProperty(dpy, w, prop, 0, 1, False, XA_ATOM, &type, &fmt, &n, &left, &p) == Success && p) {
    if (n) ret = *(Atom *)p;
    XFree(p);
  }
  return ret;
}

static void gettitle(Window w, char *buf, int size) {
  XTextProperty tp;
  char **list = NULL;
  int n;
  buf[0] = 0;
  if (!XGetTextProperty(dpy, w, &tp, atom[NET_NAME]) && !XGetWMName(dpy, w, &tp)) return;
  if (Xutf8TextPropertyToTextList(dpy, &tp, &list, &n) >= Success && list) {
    if (n) snprintf(buf, size, "%s", list[0]);
    XFreeStringList(list);
  }
  XFree(tp.value);
}

static int text(int x, const char *s, XftColor *col) {
  XGlyphInfo g;
  XftTextExtentsUtf8(dpy, font, (const FcChar8 *)s, strlen(s), &g);
  XftDrawStringUtf8(draw, col, font, x, (BAR_H + font->ascent - font->descent) / 2,
                    (const FcChar8 *)s, strlen(s));
  return g.xOff;
}

/* barra: [Apps] 1..9 | título | relógio */
#define APPS_W 60
#define WS_W   26
static void drawbar(void) {
  char buf[256], clock[32];
  time_t t = time(NULL);
  XGlyphInfo g;
  XftDrawRect(draw, &cbg, 0, 0, sw, BAR_H);
  text(10, "Apps", &cfg);
  for (int i = 0; i < NWS; i++) {
    int used = 0, x = APPS_W + i * WS_W;
    for (Client *c = clients; c; c = c->next) used |= c->ws == i;
    if (i == curws) XftDrawRect(draw, &caccent, x, 3, WS_W - 2, BAR_H - 6);
    else if (used) XftDrawRect(draw, &cdim, x, 3, WS_W - 2, BAR_H - 6);
    snprintf(buf, sizeof buf, "%d", i + 1);
    text(x + 8, buf, &cfg);
  }
  strftime(clock, sizeof clock, "%d/%m  %H:%M", localtime(&t));
  XftTextExtentsUtf8(dpy, font, (FcChar8 *)clock, strlen(clock), &g);
  if (sel[curws]) {
    int x = APPS_W + NWS * WS_W + 12;
    XRectangle r = { x, 0, sw - x - g.xOff - 24 > 0 ? sw - x - g.xOff - 24 : 0, BAR_H };
    gettitle(sel[curws]->win, buf, sizeof buf);
    XftDrawSetClipRectangles(draw, 0, 0, &r, 1);
    text(x, buf, &cfg);
    XftDrawSetClip(draw, None);
  }
  text(sw - g.xOff - 10, clock, &cfg);
}

static void sendconfigure(Client *c) {
  XWindowAttributes a;
  Window child;
  int x, y;
  if (!XGetWindowAttributes(dpy, c->win, &a)) return;
  XTranslateCoordinates(dpy, c->win, root, 0, 0, &x, &y, &child);
  XConfigureEvent ce = { .type = ConfigureNotify, .display = dpy, .event = c->win, .window = c->win,
    .x = x - a.border_width, .y = y - a.border_width, .width = a.width, .height = a.height,
    .border_width = a.border_width };
  XSendEvent(dpy, c->win, False, StructureNotifyMask, (XEvent *)&ce);
}

static void place(Client *c, int x, int y, int w, int h, int bw) {
  XSetWindowBorderWidth(dpy, c->win, bw);
  XMoveResizeWindow(dpy, c->win, x, y, w > 1 ? w : 1, h > 1 ? h : 1);
  sendconfigure(c);
}

/* mover janelas sob o ponteiro gera EnterNotify, que roubaria o foco */
static void dropenter(void) {
  XEvent e;
  XSync(dpy, False);
  while (XCheckMaskEvent(dpy, EnterWindowMask, &e));
}

static void arrange(void) {
  int n = 0, i = 0;
  Client *c;
  for (c = clients; c; c = c->next) {
    if (c->ws != curws) XMoveWindow(dpy, c->win, -2 * sw, c->y);  /* esconde */
    else if (!c->floating && !c->full) n++;
  }
  int X = GAP, Y = BAR_H + GAP, W = sw - 2 * GAP, H = sh - BAR_H - 2 * GAP;
  int l = layout[curws], mw = W * master[curws] / 100;
  for (c = clients; c; c = c->next) {
    if (c->ws != curws) continue;
    if (c->full) { place(c, 0, 0, sw, sh, 0); XRaiseWindow(dpy, c->win); continue; }
    if (c->floating) { place(c, c->x, c->y, c->w, c->h, BORDER); XRaiseWindow(dpy, c->win); continue; }
    int x = X, y = Y, w = W, h = H;
    if (l == 0 && n > 1) {            /* principal à esquerda, pilha à direita */
      if (i == 0) w = mw;
      else { x = X + mw + GAP; w = W - mw - GAP; h = H / (n - 1); y = Y + (i - 1) * h; h -= i < n - 1 ? GAP : 0; }
    } else if (l == 1) {              /* linhas */
      h = H / n; y = Y + i * h; h -= i < n - 1 ? GAP : 0;
    }
    place(c, x, y, w - 2 * BORDER, h - 2 * BORDER, BORDER);
    XLowerWindow(dpy, c->win);
    i++;
  }
  if (sel[curws] && (l == 2 || sel[curws]->full || sel[curws]->floating)) XRaiseWindow(dpy, sel[curws]->win);
  dropenter();
}

static int sendproto(Window w, Atom proto) {
  Atom *list;
  int n, ok = 0;
  if (XGetWMProtocols(dpy, w, &list, &n)) {
    while (n--) ok |= list[n] == proto;
    XFree(list);
  }
  if (ok) {
    XEvent e = { .xclient = { .type = ClientMessage, .window = w, .message_type = atom[WM_PROTOCOLS], .format = 32 } };
    e.xclient.data.l[0] = proto;
    e.xclient.data.l[1] = CurrentTime;
    XSendEvent(dpy, w, False, NoEventMask, &e);
  }
  return ok;
}

static void focus(Client *c) {
  if (!c || c->ws != curws) c = sel[curws];
  for (Client *o = clients; o; o = o->next) XSetWindowBorder(dpy, o->win, cdim.pixel);
  sel[curws] = c;
  if (c) {
    XWMHints *h = XGetWMHints(dpy, c->win);
    XSetWindowBorder(dpy, c->win, caccent.pixel);
    if (!h || !(h->flags & InputHint) || h->input) XSetInputFocus(dpy, c->win, RevertToPointerRoot, CurrentTime);
    if (h) XFree(h);
    sendproto(c->win, atom[WM_TAKE_FOCUS]);
    if (c->floating || c->full || layout[curws] == 2) XRaiseWindow(dpy, c->win);
    XChangeProperty(dpy, root, atom[NET_ACTIVE], XA_WINDOW, 32, PropModeReplace, (unsigned char *)&c->win, 1);
  } else {
    XSetInputFocus(dpy, root, RevertToPointerRoot, CurrentTime);
    XDeleteProperty(dpy, root, atom[NET_ACTIVE]);
  }
  drawbar();
}

static void clientlist(void) {
  XDeleteProperty(dpy, root, atom[NET_CLIENTS]);
  for (Client *c = clients; c; c = c->next)
    XChangeProperty(dpy, root, atom[NET_CLIENTS], XA_WINDOW, 32, PropModeAppend, (unsigned char *)&c->win, 1);
}

static void setfull(Client *c, int on) {
  c->full = on;
  XChangeProperty(dpy, c->win, atom[NET_STATE], XA_ATOM, 32, PropModeReplace,
                  (unsigned char *)&atom[NET_FULL], on);
  arrange();
}

static void manage(Window w) {
  XWindowAttributes a;
  Window trans;
  XSizeHints hints;
  long sup;
  if (find(w) || !XGetWindowAttributes(dpy, w, &a) || a.override_redirect) return;
  if (getatom(w, atom[NET_TYPE]) == atom[NET_DOCK]) { XMapWindow(dpy, w); return; }
  if (sel[curws] && sel[curws]->full) setfull(sel[curws], 0);  /* janela nova não nasce escondida */
  Client *c = calloc(1, sizeof *c), **p;
  if (!c) return;
  c->win = w;
  c->ws = curws;
  c->w = a.width; c->h = a.height;
  c->floating = getatom(w, atom[NET_TYPE]) == atom[NET_DIALOG] || XGetTransientForHint(dpy, w, &trans);
  if (XGetWMNormalHints(dpy, w, &hints, &sup) && (hints.flags & PMinSize) && (hints.flags & PMaxSize)
      && hints.min_width == hints.max_width && hints.min_height == hints.max_height)
    c->floating = 1;
  c->x = (sw - c->w) / 2;
  c->y = BAR_H + (sh - BAR_H - c->h) / 2;
  if (c->y < BAR_H) c->y = BAR_H;
  c->full = getatom(w, atom[NET_STATE]) == atom[NET_FULL];
  for (p = &clients; *p; p = &(*p)->next);
  *p = c;
  XSelectInput(dpy, w, PropertyChangeMask | EnterWindowMask);
  long state[2] = { NormalState, None };
  XChangeProperty(dpy, w, atom[WM_STATE], atom[WM_STATE], 32, PropModeReplace, (unsigned char *)state, 2);
  setcard(w, atom[NET_WMDESKTOP], c->ws);
  clientlist();
  sel[curws] = c;
  arrange();
  XMapWindow(dpy, w);
  dropenter();
  focus(c);
}

static void unmanage(Client *c) {
  Client **p;
  for (p = &clients; *p != c; p = &(*p)->next);
  Client *next = c->next;
  *p = next;
  if (sel[c->ws] == c) {
    Client *o, *pick = NULL;
    for (o = clients; o; o = o->next)
      if (o->ws == c->ws) { pick = o; if (o == next) break; }
    sel[c->ws] = pick;
  }
  free(c);
  clientlist();
  arrange();
  focus(NULL);
}

static void view(int ws) {
  if (ws < 0 || ws >= NWS || ws == curws) return;
  curws = ws;
  setcard(root, atom[NET_DESKTOP], ws);
  arrange();
  focus(NULL);
}

static void sendto(int ws) {
  Client *c = sel[curws], *o;
  if (!c || ws == curws) return;
  sel[curws] = NULL;
  c->ws = ws;
  sel[ws] = c;
  for (o = clients; o; o = o->next) if (o->ws == curws) sel[curws] = o;
  setcard(c->win, atom[NET_WMDESKTOP], ws);
  arrange();
  focus(NULL);
}

static void spawn(const char *cmd) {
  if (fork() == 0) {
    close(ConnectionNumber(dpy));
    setsid();
    signal(SIGCHLD, SIG_DFL);
    execl("/bin/sh", "sh", "-c", cmd, (char *)NULL);
    _exit(1);
  }
}
static void spawn_term(int a) { (void)a; spawn(TERM_CMD); }
static void spawn_menu(int a) { (void)a; spawn(MENU_CMD); }

static void closewin(int a) {
  (void)a;
  if (sel[curws] && !sendproto(sel[curws]->win, atom[WM_DELETE])) XKillClient(dpy, sel[curws]->win);
}

static void focusstep(int dir) {
  Client *c = sel[curws], *o, *first = NULL, *last = NULL, *prev = NULL, *next = NULL;
  if (!c || c->full) return;
  int seen = 0;
  for (o = clients; o; o = o->next) {
    if (o->ws != curws) continue;
    if (!first) first = o;
    if (o == c) { seen = 1; prev = last; }
    else if (seen && !next) next = o;
    last = o;
  }
  focus(dir > 0 ? (next ? next : first) : (prev ? prev : last));
}

static void movestep(int dir) {   /* troca a janela focada com a vizinha na lista */
  Client *c = sel[curws];
  if (!c) return;
  focusstep(dir);
  Client *o = sel[curws];
  if (o == c) return;
  Client tmp = *c;
  Client *cn = c->next, *on = o->next;
  *c = *o; *o = tmp;
  c->next = cn; o->next = on;
  sel[curws] = o;                 /* o nó "o" agora guarda a janela movida */
  arrange();
  focus(o);
}

static void resizemaster(int d) {
  int v = master[curws] + d;
  if (v >= 20 && v <= 80) { master[curws] = v; arrange(); }
}
static void setlayout(int l) { layout[curws] = l; arrange(); focus(NULL); }
static void fullscreen(int a) { (void)a; if (sel[curws]) setfull(sel[curws], !sel[curws]->full); }
static void togglefloat(int a) {
  (void)a;
  Client *c = sel[curws];
  if (!c || c->full) return;
  c->floating = !c->floating;
  if (c->floating) { c->w = sw / 2; c->h = sh / 2; c->x = sw / 4; c->y = sh / 4; }
  arrange();
}
static void restart(int a) { (void)a; do_restart = 1; running = 0; }
static void quit(int a) { (void)a; running = 0; }

static void grabkeys(void) {
  unsigned numlock = 0;
  XModifierKeymap *m = XGetModifierMapping(dpy);
  KeyCode nl = XKeysymToKeycode(dpy, XK_Num_Lock);
  for (int i = 0; i < 8 * m->max_keypermod; i++)
    if (nl && m->modifiermap[i] == nl) numlock = 1u << (i / m->max_keypermod);
  XFreeModifiermap(m);
  unsigned extra[] = { 0, LockMask, numlock, numlock | LockMask };
  XUngrabKey(dpy, AnyKey, AnyModifier, root);
  XUngrabButton(dpy, AnyButton, AnyModifier, root);
  for (int e = 0; e < 4; e++) {
    for (size_t i = 0; i < NKEYS; i++)
      XGrabKey(dpy, XKeysymToKeycode(dpy, keys[i].sym), keys[i].mod | extra[e], root, True, GrabModeAsync, GrabModeAsync);
    for (int i = 0; i < NWS; i++) {
      KeyCode k = XKeysymToKeycode(dpy, XK_1 + i);
      XGrabKey(dpy, k, MOD | extra[e], root, True, GrabModeAsync, GrabModeAsync);
      XGrabKey(dpy, k, MOD | ShiftMask | extra[e], root, True, GrabModeAsync, GrabModeAsync);
    }
    for (int b = 1; b <= 3; b += 2)
      XGrabButton(dpy, b, MOD | extra[e], root, False, ButtonPressMask, GrabModeAsync, GrabModeAsync, None, None);
  }
}

static void keypress(XKeyEvent *e) {
  KeySym s = XLookupKeysym(e, 0);
  unsigned mod = e->state & (ShiftMask | ControlMask | Mod1Mask | Mod4Mask);
  if (s >= XK_1 && s < XK_1 + NWS) {
    if (mod == MOD) view(s - XK_1);
    else if (mod == (MOD | ShiftMask)) sendto(s - XK_1);
    return;
  }
  for (size_t i = 0; i < NKEYS; i++)
    if (keys[i].sym == s && keys[i].mod == mod) { keys[i].fn(keys[i].arg); return; }
}

/* Super + botão esquerdo move, Super + direito redimensiona */
static void mousedrag(XButtonEvent *b) {
  Client *c = find(b->subwindow);
  XWindowAttributes a;
  XEvent e;
  if (!c || c->full || !XGetWindowAttributes(dpy, c->win, &a)) return;
  focus(c);
  if (XGrabPointer(dpy, root, False, ButtonReleaseMask | PointerMotionMask, GrabModeAsync, GrabModeAsync,
                   None, None, CurrentTime) != GrabSuccess) return;
  c->floating = 1;
  c->x = a.x; c->y = a.y; c->w = a.width; c->h = a.height;
  arrange();
  do {
    XMaskEvent(dpy, ButtonReleaseMask | PointerMotionMask, &e);
    if (e.type == MotionNotify) {
      int dx = e.xmotion.x_root - b->x_root, dy = e.xmotion.y_root - b->y_root;
      if (b->button == 1) place(c, c->x + dx, c->y + dy, c->w, c->h, BORDER);
      else place(c, c->x, c->y, c->w + dx, c->h + dy, BORDER);
    }
  } while (e.type != ButtonRelease);
  XUngrabPointer(dpy, CurrentTime);
  if (XGetWindowAttributes(dpy, c->win, &a)) { c->x = a.x; c->y = a.y; c->w = a.width; c->h = a.height; }
}

static void handle(XEvent *e) {
  Client *c;
  switch (e->type) {
  case MapRequest: manage(e->xmaprequest.window); break;
  case DestroyNotify: if ((c = find(e->xdestroywindow.window))) unmanage(c); break;
  case UnmapNotify: if ((c = find(e->xunmap.window))) unmanage(c); break;
  case KeyPress: keypress(&e->xkey); break;
  case MappingNotify: XRefreshKeyboardMapping(&e->xmapping); grabkeys(); break;
  case Expose: if (e->xexpose.window == bar && !e->xexpose.count) drawbar(); break;
  case PropertyNotify:
    if (sel[curws] && e->xproperty.window == sel[curws]->win &&
        (e->xproperty.atom == atom[NET_NAME] || e->xproperty.atom == XA_WM_NAME)) drawbar();
    break;
  case EnterNotify:
    if (e->xcrossing.mode == NotifyNormal && layout[curws] != 2 && (c = find(e->xcrossing.window)) && c != sel[curws])
      focus(c);
    break;
  case ButtonPress:
    if (e->xbutton.window == bar) {
      int x = e->xbutton.x;
      if (x < APPS_W) spawn_menu(0);
      else if (x < APPS_W + NWS * WS_W) view((x - APPS_W) / WS_W);
    } else mousedrag(&e->xbutton);
    break;
  case ConfigureRequest: {
    XConfigureRequestEvent *r = &e->xconfigurerequest;
    c = find(r->window);
    if (!c) {
      XWindowChanges wc = { r->x, r->y, r->width, r->height, r->border_width, r->above, r->detail };
      XConfigureWindow(dpy, r->window, r->value_mask, &wc);
    } else if (c->floating && !c->full) {
      if (r->value_mask & CWX) c->x = r->x;
      if (r->value_mask & CWY) c->y = r->y;
      if (r->value_mask & CWWidth) c->w = r->width;
      if (r->value_mask & CWHeight) c->h = r->height;
      if (c->ws == curws) place(c, c->x, c->y, c->w, c->h, BORDER);
    } else sendconfigure(c);
    break;
  }
  case ClientMessage:
    if (!(c = find(e->xclient.window))) {
      if (e->xclient.message_type == atom[NET_DESKTOP]) view(e->xclient.data.l[0]);
    } else if (e->xclient.message_type == atom[NET_STATE] &&
               ((Atom)e->xclient.data.l[1] == atom[NET_FULL] || (Atom)e->xclient.data.l[2] == atom[NET_FULL])) {
      long op = e->xclient.data.l[0];  /* 0 remove, 1 adiciona, 2 alterna */
      setfull(c, op == 1 || (op == 2 && !c->full));
    } else if (e->xclient.message_type == atom[NET_ACTIVE]) {
      view(c->ws);
      focus(c);
    }
    break;
  }
}

static void setup(void) {
  scr = DefaultScreen(dpy);
  root = RootWindow(dpy, scr);
  sw = DisplayWidth(dpy, scr);
  sh = DisplayHeight(dpy, scr);
  XSetErrorHandler(xerror_start);
  XSelectInput(dpy, root, SubstructureRedirectMask | SubstructureNotifyMask);
  XSync(dpy, False);
  XSetErrorHandler(xerror);
  XInternAtoms(dpy, atom_names, NATOMS, False, atom);

  Visual *vis = DefaultVisual(dpy, scr);
  Colormap cm = DefaultColormap(dpy, scr);
  font = XftFontOpenName(dpy, scr, FONT);
  if (!font) { fputs("capwm: nenhuma fonte encontrada\n", stderr); exit(1); }
  XftColorAllocName(dpy, vis, cm, COL_BG, &cbg);
  XftColorAllocName(dpy, vis, cm, COL_FG, &cfg);
  XftColorAllocName(dpy, vis, cm, COL_ACCENT, &caccent);
  XftColorAllocName(dpy, vis, cm, COL_DIM, &cdim);

  XSetWindowAttributes wa = { .override_redirect = True, .background_pixel = cbg.pixel,
                              .event_mask = ExposureMask | ButtonPressMask };
  bar = XCreateWindow(dpy, root, 0, 0, sw, BAR_H, 0, CopyFromParent, InputOutput, CopyFromParent,
                      CWOverrideRedirect | CWBackPixel | CWEventMask, &wa);
  XMapRaised(dpy, bar);
  draw = XftDrawCreate(dpy, bar, vis, cm);

  Window check = XCreateSimpleWindow(dpy, root, -1, -1, 1, 1, 0, 0, 0);
  Window on[2] = { root, check };
  for (int i = 0; i < 2; i++)
    XChangeProperty(dpy, on[i], atom[NET_CHECK], XA_WINDOW, 32, PropModeReplace, (unsigned char *)&check, 1);
  XChangeProperty(dpy, check, atom[NET_NAME], atom[UTF8], 8, PropModeReplace, (unsigned char *)"capwm", 5);
  XChangeProperty(dpy, root, atom[NET_SUPPORTED], XA_ATOM, 32, PropModeReplace,
                  (unsigned char *)&atom[NET_SUPPORTED], NET_WMDESKTOP - NET_SUPPORTED + 1);
  setcard(root, atom[NET_NDESKTOPS], NWS);
  Atom t; int f; unsigned long cn, left; unsigned char *cur = NULL;
  int startws = 0;                      /* mantém a área atual ao reiniciar */
  if (XGetWindowProperty(dpy, root, atom[NET_DESKTOP], 0, 1, False, XA_CARDINAL,
                         &t, &f, &cn, &left, &cur) == Success && cur) {
    if (cn && *(long *)cur >= 0 && *(long *)cur < NWS) startws = *(long *)cur;
    XFree(cur);
  }
  clientlist();

  XDefineCursor(dpy, root, XCreateFontCursor(dpy, XC_left_ptr));
  for (int i = 0; i < NWS; i++) master[i] = 55;
  grabkeys();

  Window d1, d2, *wins = NULL;   /* adota janelas já abertas (após reiniciar) */
  unsigned n;
  if (XQueryTree(dpy, root, &d1, &d2, &wins, &n)) {
    for (unsigned i = 0; i < n; i++) {
      XWindowAttributes a;
      if (XGetWindowAttributes(dpy, wins[i], &a) && a.map_state == IsViewable && !a.override_redirect) {
        Atom type; int fmt; unsigned long cnt, left; unsigned char *p = NULL;
        int ws = 0;
        if (XGetWindowProperty(dpy, wins[i], atom[NET_WMDESKTOP], 0, 1, False, XA_CARDINAL,
                               &type, &fmt, &cnt, &left, &p) == Success && p) {
          if (cnt && *(long *)p < NWS) ws = *(long *)p;
          XFree(p);
        }
        curws = ws;
        manage(wins[i]);
      }
    }
    if (wins) XFree(wins);
  }
  curws = startws;
  setcard(root, atom[NET_DESKTOP], curws);
  arrange();
  focus(NULL);
}

int main(int argc, char **argv) {
  (void)argc;
  setlocale(LC_ALL, "");
  signal(SIGCHLD, SIG_IGN);   /* sem processos zumbis */
  if (!(dpy = XOpenDisplay(NULL))) { fputs("capwm: não abriu o display\n", stderr); return 1; }
  setup();
  int fd = ConnectionNumber(dpy);
  time_t minute = 0;
  while (running) {
    while (running && XPending(dpy)) {
      XEvent e;
      XNextEvent(dpy, &e);
      handle(&e);
    }
    if (!running) break;
    if (time(NULL) / 60 != minute) { minute = time(NULL) / 60; drawbar(); XFlush(dpy); continue; }
    fd_set r;
    FD_ZERO(&r);
    FD_SET(fd, &r);
    struct timeval tv = { 60 - time(NULL) % 60, 0 };  /* dorme até o próximo minuto */
    select(fd + 1, &r, NULL, NULL, &tv);
  }
  XCloseDisplay(dpy);
  if (do_restart) execvp(argv[0], argv);
  return 0;
}
