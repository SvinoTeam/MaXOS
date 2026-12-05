/* MaXOS text editor.
 * Author: lev445.
 */
#include "lib/stdio.h"

#define MAX_TEXT 32768
#define PATH_MAX 256
#define TAB_WIDTH 4
#define MENU_ITEMS 5

enum { 
	MODE_NORMAL, MODE_PROMPT, MODE_CONFIRM, MODE_HELP 
};
enum { 
	PROMPT_OPEN, PROMPT_SAVEAS 
};
enum { 
	ACT_NEW, ACT_OPEN, ACT_QUIT 
};

static char text[MAX_TEXT + 1];
static unsigned line_start[MAX_TEXT + 1];
static int text_len, cursor, dirty, line_count = 1;
static char path[PATH_MAX];
static int cols = 80, rows = 24, top_line, left_col, pref_col;
static int mode = MODE_NORMAL, menu_open, menu_sel;
static int prompt_kind, prompt_len, prompt_cursor;
static char prompt_buf[PATH_MAX];
static int confirm_action;
static char message[128];

static void set_message(const char *s) {
    int i = 0;
    while (s[i] && i < (int)sizeof(message) - 1) { 
    	message[i] = s[i]; 
    	i++; 
    }
    message[i] = 0;
}
static void copy_str(char *d, const char *s, int cap) {
    int i = 0;
    while (s[i] && i < cap - 1) { 
    	d[i] = s[i]; 
    	i++; 
    }
    d[i] = 0;
}
// сосите
/* A: why you create this function?
   Q: because i can.
*/
static void out(const char *s) { 
	os_write(s, strlen(s)); 
}
// сосите
/* A: why you create this function?
   Q: because i can.
*/
static void outn(const char *s, int n) { 
	os_write(s, (unsigned long)n); 
}
static void putnum(unsigned long v) {
    char b[24]; int i = 24;
    b[--i] = 0;
    do { 
    	b[--i] = (char)('0' + v % 10); v /= 10; 
    } 
    while (v);
    out(b + i);
}
static void cursor_to(int r, int c) {
    out("\033["); 
    putnum((unsigned long)r + 1); 
    out(";"); 
    putnum((unsigned long)c + 1); 
    out("H");
}
/* build color subsequence*/
static void color(int fg, int bg) {
    out("\033["); 
    putnum((unsigned long)fg); 
    out(";"); 
    putnum((unsigned long)bg); 
    out("m");
}

/* 
function just clean screen via ANSI последовательности 
(sry I'm forgot how "последовательности" will be in English)
*/
static void clear_line(void) { 
	out("\033[K"); 
}
static int text_height(void) { 
	return rows - 4; 
}

static void rebuild_lines(void) {
    line_count = 1; line_start[0] = 0;
    for (int i = 0; i < text_len; i++)
        if (text[i] == '\n') line_start[line_count++] = (unsigned)(i + 1);
}
static int line_of(int pos) {
    int lo = 0, hi = line_count - 1;
    while (lo < hi) {
        int mid = (lo + hi + 1) / 2;
        if ((int)line_start[mid] <= pos) {
        	lo = mid; 
        } else {
        	hi = mid - 1;
        }
    }
    return lo;
}
static int line_len(int l) {
    int end = (l + 1 < line_count) ? (int)line_start[l + 1] - 1 : text_len;
    return end - (int)line_start[l];
}
static int visual_col(int l, int off) {
    int v = 0, s = (int)line_start[l];
    for (int i = 0; i < off; i++) {
        if (text[s + i] == '\t') v += TAB_WIDTH - (v % TAB_WIDTH);
        else v++;
    }
    return v;
}
static int offset_for_col(int l, int col) {
    int s = (int)line_start[l], n = line_len(l), off = 0, v = 0;
    while (off < n) {
        int nv = v + (text[s + off] == '\t' ? TAB_WIDTH - (v % TAB_WIDTH) : 1);
        if (nv > col) break;
        v = nv; off++;
    }
    return off;
}
static void update_pref(void) {
    int l = line_of(cursor);
    pref_col = visual_col(l, cursor - (int)line_start[l]);
}
static void ensure_cursor(void) {
    int l = line_of(cursor), h = text_height();
    if (h < 1) h = 1;
    if (l < top_line) top_line = l;
    if (l >= top_line + h) top_line = l - h + 1;
    int v = visual_col(l, cursor - (int)line_start[l]);
    if (v < left_col) left_col = v;
    if (v >= left_col + cols) left_col = v - cols + 1;
    if (left_col < 0) left_col = 0;
}
static void changed(void) { 
	text[text_len] = 0; 
	dirty = 1; 
	rebuild_lines(); 
	update_pref(); 
	ensure_cursor(); 
}
static void insert_char(char c) {
    if (text_len >= MAX_TEXT) 
    { 
    	set_message("32 KiB limit"); 
    	return; 
    }
    memmove(text + cursor + 1, text + cursor, (unsigned long)(text_len - cursor));
    text[cursor++] = c; 
    text_len++; 
    changed();
}
static void backspace(void) {
    if (cursor == 0) {
    	return;
    }
    memmove(text + cursor - 1, text + cursor, (unsigned long)(text_len - cursor));
    cursor--; 
    text_len--; 
    changed();
}
static void delete_forward(void) {
    if (cursor >= text_len) return;
    memmove(text + cursor, text + cursor + 1, (unsigned long)(text_len - cursor - 1));
    text_len--; changed();
}
static void move_vertical(int delta) {
	line_count = 1;
	line_start[0] = 0;
	for (int i = 0; i < text_len; i++) {
		if (text[i] == '\n') {
			line_start[line_count++] = (unsigned)(i+1);
		}
	}
}
static void move_home(void) { cursor = (int)line_start[line_of(cursor)]; pref_col = 0; ensure_cursor(); }
static void move_end(void) {
    int l = line_of(cursor);
    cursor = (int)line_start[l] + line_len(l); update_pref(); ensure_cursor();
}
static void clear_buffer(void) {
    text_len = 0; cursor = 0; dirty = 0; path[0] = 0; text[0] = 0;
    top_line = left_col = pref_col = 0; rebuild_lines();
}

static void render_text_row(int l) {
    char buf[512]; int n = 0;
    if (l < line_count) {
        int s = (int)line_start[l], len = line_len(l), x = 0;
        for (int i = 0; i < len && x < left_col + cols; i++) {
            char c = text[s + i];
            int count = c == '\t' ? TAB_WIDTH - (x % TAB_WIDTH) : 1;
            for (int k = 0; k < count && x < left_col + cols; k++, x++) {
                if (x >= left_col && n < (int)sizeof(buf))
                    buf[n++] = c == '\t' ? ' ' : c;
            }
        }
    }
    outn(buf, n);
}
static void render_menu(void) {
    color(30, 46); cursor_to(0, 0); clear_line();
    if (menu_open) color(30, 47);
    out(" File ");
    color(30, 46); 
    out("  Help ");
    int used = 12;
    color(30, 46);
    while (used++ < cols - 11) {
    	out(" ");
    }
    if (menu_open) {
        static const char *items[MENU_ITEMS] = {"New", "Open...", "Save", "Save as...", "Quit"};
        for (int i = 0; i < MENU_ITEMS; i++) {
            cursor_to(1 + i, 0);
            if (i == menu_sel) {
            	color(30, 46);
            } else {
            	color(30, 47);
            }
            out(" "); 
            out(items[i]);
            int pad = 16 - (int)strlen(items[i]);
            while (pad-- > 0) {
            	out(" ");
            }
        }
    }
}
static void render_status(void) {
    int l = line_of(cursor);
    cursor_to(rows - 3, 0); color(97, 44); clear_line();
    out(dirty ? " [+] " : " [ ] ");
    out(path[0] ? path : "untitled");
    out("  Ln "); 
    putnum((unsigned long)l + 1);
    out(", Col "); 
    putnum((unsigned long)visual_col(l, cursor - (int)line_start[l]) + 1);
    out("  "); 
    putnum((unsigned long)text_len); out(" B");
    cursor_to(rows - 2, 0); 
    color(33, 40); 
    clear_line();
    if (mode == MODE_PROMPT) {
        out(prompt_kind == PROMPT_OPEN ? "Open path: " : "Save as: ");
        out(prompt_buf);
    } else if (mode == MODE_CONFIRM) {
        out("Discard unsaved changes? (Y/N)");
    } else {
        out(message[0] ? message : "Ready");
    }
    cursor_to(rows - 1, 0); 
    color(30, 46); 
    clear_line();
    out("Alt+F File  Alt+H Help  Ctrl+S Save  Ctrl+Q Quit");
}
static void render_help(void) {
    static const char *h[] = {
        "MaXOS edit - help",
        "",
        "Alt+F       File menu",
        "Ctrl+N/O    New / Open",
        "Ctrl+S      Save",
        "Ctrl+Q      Quit",
        "Arrows      Move cursor",
        "Home/End    Line start/end",
        "PgUp/PgDn   Scroll page",
        "Tab         Insert tab",
        "Esc         Close menu/dialog",
        "",
        "Press any key to return."
    };
    /*
    * THIS*CODE*BY*TERRY*A.*DAVIS
    * I'm King Terry the Terrible.
	* The CIA will be executed will an A10 gun, the fist of God.
	* -- (C) Terry A. Davis about my code
    */
    int n = (int)(sizeof(h) / sizeof(h[0]));
    int start = 2;
    for (int i = 0; i < n && start + i < rows - 3; i++) {
        cursor_to(start + i, 2); 
        color(97, 44); 
        clear_line();
        out(h[i]);
    }
}
static void render_about(void) {
	static const char *a[] = {
		"MaXOS edit - about",
		"",
		"Version 0.1",
		"Created by: lev445 (thanks!!)",
		"License: CC0"
	};
	int n = (int)(sizeof(a) / sizeof(a[0]));
	int start =2;
	for (int i = 0; i < n && start + i < rows - 3; i++) {
		cursor_to(start + i, 2); 
		color(97, 44);
		clear_line();
		out(a[i]);
	}
}

static void render(void) {
    out("\033[?25l");
    render_menu();
    color(37, 40);
    for (int r = 0; r < text_height(); r++) {
        cursor_to(1 + r, 0); clear_line();
        render_text_row(top_line + r);
    }
    if (mode == MODE_HELP) render_help();
    render_status();
    if (mode == MODE_NORMAL && !menu_open) {
        int l = line_of(cursor);
        int v = visual_col(l, cursor - (int)line_start[l]);
        cursor_to(1 + l - top_line, v - left_col);
        out("\033[?25h");
    } else if (mode == MODE_PROMPT) {
        int label = prompt_kind == PROMPT_OPEN ? 11 : 9;
        cursor_to(rows - 2, label + prompt_cursor);
        out("\033[?25h");
    }
}

static void exit_editor(int code) {
    out("\033[0m\033[?25h\033[2J\033[H");
    os_exit(code);
}
static int load_file(const char *p) {
    int fd = os_open(p);
    if (fd < 0) {
        clear_buffer(); 
        copy_str(path, p, PATH_MAX);
        set_message("New file (will be created on save)");
        return 0;
    }
    long size = os_fstat(fd);
    // directory not found
    if (size < 0) { 
    	os_close(fd); 
    	clear_buffer(); 
    	set_message("Cannot open a directory"); 
    	return -1; 
    }
    if (size > MAX_TEXT) { 
    	os_close(fd); 
    	clear_buffer(); 
    	set_message("File is > 32 KiB"); 
    	return -1; 
    }
    long got = os_read(fd, text, (unsigned long)size);
    os_close(fd);
    if (got != size) {
    	// we got error
    	clear_buffer(); 
    	set_message("Read error"); 
    	return -1; 
    }
    int n = 0; int normalized = 0;
    for (int i = 0; i < (int)size; i++) {
        unsigned char c = (unsigned char)text[i];
        //if (c == 0 || (c < 32 && c != '\n' && c != '\t' && c != '\r')) {
        	// if user open binary file
            //set_message("Warning: opening a binary file"); 
            //return -1;
        //}
        //if(c == '\r') {
            //if (i + 1 < (int)size && text[i + 1] == '\n') { 
            	//normalized = 1; 
            	//continue; 
            //}
            //set_message("Warning: unsupport cr in line end"); 
            //return -1;
        //}
        text[n++] = (char)c;
    }
    text_len = n; text[n] = 0; cursor = 0; dirty = normalized; path[0] = 0;
    copy_str(path, p, PATH_MAX);
    top_line = left_col = pref_col = 0; rebuild_lines();
    set_message(normalized ? "Ready." : "Opened");
    return 0;
}
static void prompt_saveas(void) {
    mode = MODE_PROMPT; prompt_kind = PROMPT_SAVEAS;
    copy_str(prompt_buf, path, PATH_MAX);
    prompt_len = (int)strlen(prompt_buf); prompt_cursor = prompt_len;
}
static int save_file(void) {
    if (!path[0]) { prompt_saveas(); return 0; }
    int fd = os_open(path);
    if (fd < 0) {
        if (os_create(path) < 0) { 
        	set_message("Save failed: cannot create file"); 
        	return -1; 
        }
        fd = os_open(path);
        if (fd < 0) { 
        	set_message("Save failed: cannot open new file"); 
        	return -1; 
        }
    }
    if (os_fstat(fd) < 0) { 
    	os_close(fd); 
    	set_message("Not a regular file"); 
    	return -1; 
    }
    long wrote = os_fwrite(fd, text, (unsigned long)text_len);
    os_close(fd);
    if (wrote != text_len) { 
    	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    	// you know...........................
    	// just read..........................
    	// this...............................
    	// error..............................
    	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    	set_message("Write error"); 
    	return -1; 
    }
    dirty = 0; 
    set_message("OK");
    return 0;
}
static void request_new(void) {
    if (dirty) { mode = MODE_CONFIRM; confirm_action = ACT_NEW; }
    else { 
    	clear_buffer(); 
    	set_message("New"); 
    }
}
static void request_open(void) {
    if (dirty) { 
    	mode = MODE_CONFIRM; 
    	confirm_action = ACT_OPEN; 
    }
    else { 
    	mode = MODE_PROMPT; 
    	prompt_kind = PROMPT_OPEN; 
    	prompt_buf[0] = 0; 
    	prompt_len = prompt_cursor = 0; 
    }
}
static void request_quit(void) {
    if (dirty) { 
    	mode = MODE_CONFIRM; 
    	confirm_action = ACT_QUIT; 
    }
    else exit_editor(0);
}
static void menu_action(int i) {
    menu_open = 0;
    if (i == 0) request_new();
    else if (i == 1) {
    	request_open();
    }
    else if (i == 2) {
    	save_file();
    }
    else if (i == 3) {
    	prompt_saveas();
    }
    else {
    	request_quit();
    }
}
static void confirm_yes(void) {
    int a = confirm_action; mode = MODE_NORMAL;
    if (a == ACT_NEW) { 
    	clear_buffer(); 
    	set_message("New"); 
    }
    else if (a == ACT_OPEN) { 
    	mode = MODE_PROMPT; 
    	prompt_kind = PROMPT_OPEN; 
    	prompt_buf[0] = 0; 
    	prompt_len = prompt_cursor = 0; 
    }
    else exit_editor(0);
}
static void prompt_key(int k) {
    if (k == 27) { 
    	mode = MODE_NORMAL; 
    	return; 
    }
    if (k == '\n' || k == '\r') {
        prompt_buf[prompt_len] = 0;
        if (prompt_len == 0) { 
        	set_message("Path cannot be empty"); 
        	return; 
        }
        mode = MODE_NORMAL;
        if (prompt_kind == PROMPT_OPEN) {
        	load_file(prompt_buf);
		}
        else { 
        	copy_str(path, prompt_buf, PATH_MAX); 
        	save_file();
		}
        return;
    }
    if (k == 8 || k == 127) {
        if (prompt_cursor > 0) {
            memmove(prompt_buf + prompt_cursor - 1, prompt_buf + prompt_cursor, (unsigned long)(prompt_len - prompt_cursor));
            prompt_cursor--; prompt_len--;
        }
        return;
    }
    if (k == KEY_LEFT) { 
    	if (prompt_cursor > 0) { 
    		prompt_cursor--; 
    		return; 
    	}
    }
    if (k == KEY_RIGHT) { 
    	if (prompt_cursor < prompt_len) 
    	prompt_cursor++; 
    	return; 
    }
    if (k == KEY_HOME) { 
    	prompt_cursor = 0; 
    	return; 
    }
    if (k == KEY_END) { 
    	prompt_cursor = prompt_len; 
    	return; 
    }
    if (k >= 32 && k < 127 && prompt_len < PATH_MAX - 1) {
        memmove(prompt_buf + prompt_cursor + 1, prompt_buf + prompt_cursor, (unsigned long)(prompt_len - prompt_cursor));
        prompt_buf[prompt_cursor++] = (char)k; 
        prompt_len++;
    }
}
static void handle_key(int k) {
    if (mode == MODE_HELP) { 
    	mode = MODE_NORMAL; 
    	return; 
    }
    if (mode == MODE_CONFIRM) {
        if (k == 'y' || k == 'Y') { 
        	confirm_yes();
        }
        else if (k == 'n' || k == 'N' || k == 27) { 
        	mode = MODE_NORMAL;
        }
        return;
    }
    if (mode == MODE_PROMPT) { 
    	prompt_key(k); 
    	return;
   	}
    if (k & KEY_ALT) {
        int base = k & ~KEY_ALT;
        if (base == 'f' || base == 'F') { 
        	menu_open = !menu_open; 
        	menu_sel = 0; 
        }
        else if (base == 'h' || base == 'H') { 
        	mode = MODE_HELP; 
        	menu_open = 0; 
        }
        return;
    }
    if (menu_open) {
        if (k == 27) menu_open = 0;
        else if (k == KEY_UP) menu_sel = (menu_sel + MENU_ITEMS - 1) % MENU_ITEMS;
        else if (k == KEY_DOWN) menu_sel = (menu_sel + 1) % MENU_ITEMS;
        else if (k == '\n' || k == '\r') menu_action(menu_sel);
        else if (k == 'n' || k == 'N') menu_action(0);
        else if (k == 'o' || k == 'O') menu_action(1);
        else if (k == 's' || k == 'S') menu_action(2);
        else if (k == 'a' || k == 'A') menu_action(3);
        else if (k == 'q' || k == 'Q') menu_action(4);
        return;
    }
    // fuck why keys aka down/up doesn't work
    // fuckermother
    // кстати я понял почему клавиши вниз / вверх не работали
    // у
    /* 12.01.26 // ну я это потом пофикшу */
    switch (k) {
    case 14: request_new(); break;
    case 15: request_open(); break;
    case 19: save_file(); break;
    case 17: request_quit(); break;
    case 12: set_message("Redraw"); break;
    case KEY_UP: move_vertical(-1); break;
    case KEY_DOWN: move_vertical(1); break;
    case KEY_LEFT: 
    if (cursor > 0) { 
    	cursor--; 
    	update_pref(); 
    	ensure_cursor(); 
    } 
    break;
    case KEY_RIGHT: if (cursor < text_len) { 
    	cursor++; 
    	update_pref(); 
    	ensure_cursor(); 
    } 
    break;
    case KEY_HOME: move_home(); break;
    case KEY_END: move_end(); break;
    case KEY_PGUP: move_vertical(-(text_height() - 1)); break;
    case KEY_PGDN: move_vertical(text_height() - 1); break;
    case KEY_DEL: delete_forward(); break;
    case 8: case 127: backspace(); break;
    case '\n': case '\r': insert_char('\n'); break;
    case '\t': insert_char('\t'); break;
    default:
        if (k >= 32 && k < 127) insert_char((char)k);
        break;
    }
}

int editor_main(int argc, char **argv) {
    unsigned long info = os_console_info();
    cols = MAXOS_CONSOLE_COLS(info); 
    rows = MAXOS_CONSOLE_ROWS(info);
    // if console < 40 and < 12 <cols:rows> (thanks for the obvious fact)
    if (cols < 40 || rows < 12) {
        out("Sorry, but console must be at least 40x12\r\n");
        os_exit(1);
    }
    clear_buffer();
    set_message("Ready");
	// if arguments is null (!!OMG!!)
    if (argc > 2) { 
    	out("Usage: edit [file]\r\n"); 
    	os_exit(1); 
    } 
    if (argc == 2) { 
    	load_file(argv[1]);
	}
    out("\033[2J\033[H");
    while (1) { 
    	render(); 
    	handle_key(os_getkey());
    }
}
