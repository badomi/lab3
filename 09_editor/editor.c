#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

GtkWidget *window;
GtkWidget *textview;
GtkWidget *status_label;
char filename[1024] = "";
char data[100000];

void quit(GtkWidget *w, gpointer d)
{
    g_application_quit(G_APPLICATION(d));
}

void load_file(char *path)
{
    GtkTextBuffer *buffer;
    char msg[1100];
    int fd, n, total = 0;

    fd = open(path, O_RDONLY);
    if (fd < 0) {
        gtk_label_set_text(GTK_LABEL(status_label), "파일을 열 수 없습니다.");
        return;
    }
    while ((n = read(fd, data + total, sizeof(data) - 1 - total)) > 0)
        total += n;
    data[total] = '\0';
    close(fd);

    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    gtk_text_buffer_set_text(buffer, data, -1);

    strcpy(filename, path);
    gtk_window_set_title(GTK_WINDOW(window), filename);
    snprintf(msg, sizeof(msg), "열기 완료: %s (%d bytes)", path, total);
    gtk_label_set_text(GTK_LABEL(status_label), msg);
    printf("open %s\n", path);
}

void save_file(char *path)
{
    GtkTextBuffer *buffer;
    GtkTextIter start, end;
    char *text;
    char msg[1100];
    int fd;

    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    gtk_text_buffer_get_start_iter(buffer, &start);
    gtk_text_buffer_get_end_iter(buffer, &end);
    text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);

    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        gtk_label_set_text(GTK_LABEL(status_label), "파일을 저장할 수 없습니다.");
        g_free(text);
        return;
    }
    write(fd, text, strlen(text));
    close(fd);

    strcpy(filename, path);
    gtk_window_set_title(GTK_WINDOW(window), filename);
    snprintf(msg, sizeof(msg), "저장 완료: %s (%d bytes)", path, (int)strlen(text));
    gtk_label_set_text(GTK_LABEL(status_label), msg);
    printf("save %s\n", path);
    g_free(text);
}

static void open_finish(GObject *src, GAsyncResult *res, gpointer d)
{
    GtkFileDialog *dialog = GTK_FILE_DIALOG(src);
    GError *error = NULL;
    GFile *file = gtk_file_dialog_open_finish(dialog, res, &error);

    if (file != NULL) {
        char *path = g_file_get_path(file);
        load_file(path);
        g_free(path);
        g_object_unref(file);
    } else {
        gtk_label_set_text(GTK_LABEL(status_label), "파일 선택이 취소되었습니다.");
        g_clear_error(&error);
    }
}

static void save_finish(GObject *src, GAsyncResult *res, gpointer d)
{
    GtkFileDialog *dialog = GTK_FILE_DIALOG(src);
    GError *error = NULL;
    GFile *file = gtk_file_dialog_save_finish(dialog, res, &error);

    if (file != NULL) {
        char *path = g_file_get_path(file);
        save_file(path);
        g_free(path);
        g_object_unref(file);
    } else {
        gtk_label_set_text(GTK_LABEL(status_label), "저장이 취소되었습니다.");
        g_clear_error(&error);
    }
}

void new_activate(GSimpleAction *action, GVariant *parameter, gpointer d)
{
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));

    gtk_text_buffer_set_text(buffer, "", -1);
    filename[0] = '\0';
    gtk_window_set_title(GTK_WINDOW(window), "새 파일");
    gtk_label_set_text(GTK_LABEL(status_label), "새 파일");
}

void open_activate(GSimpleAction *action, GVariant *parameter, gpointer d)
{
    GtkFileDialog *dialog = gtk_file_dialog_new();

    gtk_file_dialog_set_title(dialog, "파일 열기");
    gtk_file_dialog_open(dialog, GTK_WINDOW(window), NULL, open_finish, NULL);
    g_object_unref(dialog);
}

void saveas_activate(GSimpleAction *action, GVariant *parameter, gpointer d)
{
    GtkFileDialog *dialog = gtk_file_dialog_new();

    gtk_file_dialog_set_title(dialog, "다른 이름으로 저장");
    gtk_file_dialog_save(dialog, GTK_WINDOW(window), NULL, save_finish, NULL);
    g_object_unref(dialog);
}

void save_activate(GSimpleAction *action, GVariant *parameter, gpointer d)
{
    if (strlen(filename) == 0)
        saveas_activate(action, parameter, d);
    else
        save_file(filename);
}

void quit_activate(GSimpleAction *action, GVariant *parameter, gpointer d)
{
    g_application_quit(G_APPLICATION(d));
}

static void activate(GtkApplication *app, gpointer d)
{
    GtkWidget *menubar, *scrolled_win, *vbox;
    const char *new_accels[] = {"<Control>n", NULL};
    const char *open_accels[] = {"<Control>o", NULL};
    const char *save_accels[] = {"<Control>s", NULL};

    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "새 파일");
    gtk_window_set_default_size(GTK_WINDOW(window), 600, 400);
    g_signal_connect(window, "destroy", G_CALLBACK(quit), app);

    GSimpleAction *new_action = g_simple_action_new("new", NULL);
    g_signal_connect(new_action, "activate", G_CALLBACK(new_activate), NULL);
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(new_action));

    GSimpleAction *open_action = g_simple_action_new("open", NULL);
    g_signal_connect(open_action, "activate", G_CALLBACK(open_activate), NULL);
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(open_action));

    GSimpleAction *save_action = g_simple_action_new("save", NULL);
    g_signal_connect(save_action, "activate", G_CALLBACK(save_activate), NULL);
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(save_action));

    GSimpleAction *saveas_action = g_simple_action_new("saveas", NULL);
    g_signal_connect(saveas_action, "activate", G_CALLBACK(saveas_activate), NULL);
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(saveas_action));

    GSimpleAction *quit_action = g_simple_action_new("quit", NULL);
    g_signal_connect(quit_action, "activate", G_CALLBACK(quit_activate), app);
    g_action_map_add_action(G_ACTION_MAP(window), G_ACTION(quit_action));

    gtk_application_set_accels_for_action(app, "win.new", new_accels);
    gtk_application_set_accels_for_action(app, "win.open", open_accels);
    gtk_application_set_accels_for_action(app, "win.save", save_accels);

    GMenu *menubar_model = g_menu_new();
    GMenu *file_menu = g_menu_new();
    g_menu_append(file_menu, "새 파일", "win.new");
    g_menu_append(file_menu, "열기", "win.open");
    g_menu_append(file_menu, "저장", "win.save");
    g_menu_append(file_menu, "다른 이름으로 저장", "win.saveas");
    g_menu_append(file_menu, "종료", "win.quit");
    g_menu_append_submenu(menubar_model, "파일", G_MENU_MODEL(file_menu));
    menubar = gtk_popover_menu_bar_new_from_model(G_MENU_MODEL(menubar_model));

    textview = gtk_text_view_new();
    scrolled_win = gtk_scrolled_window_new();
    gtk_widget_set_hexpand(scrolled_win, TRUE);
    gtk_widget_set_vexpand(scrolled_win, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled_win), textview);

    status_label = gtk_label_new("새 파일");

    vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_append(GTK_BOX(vbox), menubar);
    gtk_box_append(GTK_BOX(vbox), scrolled_win);
    gtk_box_append(GTK_BOX(vbox), status_label);

    gtk_window_set_child(GTK_WINDOW(window), vbox);
    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char *argv[])
{
    GtkApplication *app;
    int status;

    app = gtk_application_new("com.example.editor", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}
