// === client/gui/gui_logic.c ===
#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 宣告 common 模組的日誌接口，免得編譯報錯
void ucsb_core_log(const char *level, const char *format, ...);
void register_gui_log_hook(void (*callback)(const char *));

// 二維資料表欄位定義
enum { COL_CHECK = 0, COL_NAME, NUM_COLS };

// 乾淨的按鈕列舉型態
typedef enum { ACTION_UPLOAD, ACTION_DOWNLOAD, ACTION_APPLY } ActionType;

// 全域 GUI 日誌快取緩衝區
static GtkTextBuffer *gui_text_buffer = NULL;

// 這是傳給 common 日誌系統的秘密通道：負責把收到的日誌文字刷進 GTK 畫面
void _backend_log_to_gtk_view(const char *final_log_msg) {
    if (!gui_text_buffer) return;
    
    GtkTextIter end_iter;
    gtk_text_buffer_get_end_iter(gui_text_buffer, &end_iter);
    gtk_text_buffer_insert(gui_text_buffer, &end_iter, final_log_msg, -1);
}

// =========================================================================
// 🔥 核心商業邏輯函數（你未來的 Socket 網路通訊、cpcfg 核心直接寫在這裡！）
// =========================================================================
// 這裡面已經沒有任何 GTK 的噁心程式碼了，全部轉換成了最純粹的 C 語言標準結構！
void handle_ucsb_routing_logic(ActionType action, const char *selected_device, char **selected_apps, int app_count) {
    
    // 呼叫你原本的日誌系統，它會自動寫檔、輸出終端機，並「即時」顯示在 UI 日誌分頁上！
    switch (action) {
        case ACTION_UPLOAD:
            ucsb_core_log("INFO", "收到 UI 動作指令：開始上傳配置 📤"); [cite: 35]
            break;
        case ACTION_DOWNLOAD:
            ucsb_core_log("INFO", "收到 UI 動作指令：開始下載配置 📥"); [cite: 38]
            break;
        case ACTION_APPLY:
            ucsb_core_log("INFO", "收到 UI 動作指令：開始應用配置 ⚡"); [cite: 42]
            break;
    }

    // 檢查是否有選取設備
    if (!selected_device) {
        ucsb_core_log("WARN", "錯誤：用戶未選取任何目標設備！動作終止。");
        return;
    }

    ucsb_core_log("INFO", "目標通訊設備 => %s", selected_device);
    ucsb_core_log("INFO", "本次選取的軟體總數 => %d 個", app_count);

    // 巡覽所有被勾選的軟體字串
    for (int i = 0; i < app_count; i++) {
        ucsb_core_log("DEBUG", " ➔ 正在包裝並準備傳輸軟體項目: %s", selected_apps[i]);
        
        /* * 💡 在這裡放你未來的通訊邏輯！例如：
         * if (action == ACTION_UPLOAD) {
         * int fd = connect_to_pve(selected_device);
         * send_config_file(fd, selected_apps[i]);
         * }
         */
    }
    
    ucsb_core_log("SUCCESS", "配置路由模組處理完成。\n");
}


// =========================================================================
// 🛑 以下皆為底層 GTK 封裝功能（放著當黑盒子即可，不需理會與修改）
// =========================================================================

// 單選與複選底層觸發器
void _gtk_cb_cell_toggled(GtkCellRendererToggle *cell_toggle, gchar *path_str, gpointer user_data) {
    GtkListStore *store = GTK_LIST_STORE(user_data);
    GtkTreeIter iter;
    const gchar *type = g_object_get_data(G_OBJECT(store), "type");

    if (g_strcmp0(type, "devices") == 0) {
        // 設備欄強制單選
        if (gtk_tree_model_get_iter_first(GTK_TREE_MODEL(store), &iter)) {
            do { gtk_list_store_set(store, &iter, COL_CHECK, FALSE, -1); } 
            while (gtk_tree_model_iter_next(GTK_TREE_MODEL(store), &iter));
        }
        if (gtk_tree_model_get_iter_from_string(GTK_TREE_MODEL(store), &iter, path_str)) {
            gtk_list_store_set(store, &iter, COL_CHECK, TRUE, -1);
            gchar *name;
            gtk_tree_model_get(GTK_TREE_MODEL(store), &iter, COL_NAME, &name, -1);
            ucsb_core_log("UI", "目標設備切換至: %s", name);
            g_free(name);
        }
    } else {
        // 軟體欄自由複選
        if (gtk_tree_model_get_iter_from_string(GTK_TREE_MODEL(store), &iter, path_str)) {
            gboolean state;
            gtk_tree_model_get(GTK_TREE_MODEL(store), &iter, COL_CHECK, &state, -1);
            gtk_list_store_set(store, &iter, COL_CHECK, !state, -1);
        }
    }
}

// 軟體欄一鍵全選底層功能
void _gtk_cb_chk_all_toggled(GtkToggleButton *toggle_button, gpointer user_data) {
    GtkListStore *store = GTK_LIST_STORE(user_data);
    GtkTreeIter iter;
    gboolean is_active = gtk_toggle_button_get_active(toggle_button);
    
    if (gtk_tree_model_get_iter_first(GTK_TREE_MODEL(store), &iter)) {
        do { gtk_list_store_set(store, &iter, COL_CHECK, is_active, -1); } 
        while (gtk_tree_model_iter_next(GTK_TREE_MODEL(store), &iter));
    }
    ucsb_core_log("UI", "軟體列表已執行全選/全取消變更。");
}

// 按鈕點擊底層收割器：負責提煉資料轉換成純 C 陣列丟給 handle_ucsb_routing_logic
void _gtk_cb_action_clicked(GtkButton *btn, gpointer data) {
    GtkBuilder *builder = GTK_BUILDER(data);
    ActionType action;
    const gchar *id = gtk_buildable_get_name(GTK_BUILDABLE(btn));
    
    if (g_strcmp0(id, "btn_upload") == 0) action = ACTION_UPLOAD;
    else if (g_strcmp0(id, "btn_download") == 0) action = ACTION_DOWNLOAD;
    else action = ACTION_APPLY;

    GtkTreeModel *dev_model = gtk_tree_view_get_model(GTK_TREE_VIEW(gtk_builder_get_object(builder, "tree_devices"))); [cite: 13]
    GtkTreeModel *app_model = gtk_tree_view_get_model(GTK_TREE_VIEW(gtk_builder_get_object(builder, "tree_apps"))); [cite: 26]
    GtkTreeIter iter;
    gboolean is_checked;
    
    char *target_device = NULL;
    if (gtk_tree_model_get_iter_first(dev_model, &iter)) {
        do {
            gtk_tree_model_get(dev_model, &iter, COL_CHECK, &is_checked, COL_NAME, &target_device, -1);
            if (is_checked) break;
            g_free(target_device); target_device = NULL;
        } while (gtk_tree_model_iter_next(dev_model, &iter));
    }

    char **app_list = malloc(sizeof(char *) * 100);
    int app_count = 0;
    if (gtk_tree_model_get_iter_first(app_model, &iter)) {
        do {
            char *app_name;
            gtk_tree_model_get(app_model, &iter, COL_CHECK, &is_checked, COL_NAME, &app_name, -1);
            if (is_checked) {
                app_list[app_count] = app_name;
                app_count++;
            } else { g_free(app_name); }
        } while (gtk_tree_model_iter_next(app_model, &iter));
    }

    handle_ucsb_routing_logic(action, target_device, app_list, app_count);

    if (target_device) g_free(target_device);
    for (int i = 0; i < app_count; i++) g_free(app_list[i]);
    free(app_list);
}

void _helper_init_tree(GtkTreeView *tree_view, GtkListStore *store, const char *title) {
    GtkCellRenderer *renderer_check = gtk_cell_renderer_toggle_new();
    GtkCellRenderer *renderer_text = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *column = gtk_tree_view_column_new();
    gtk_tree_view_column_set_title(column, title);
    gtk_tree_view_column_pack_start(column, renderer_check, FALSE);
    gtk_tree_view_column_pack_start(column, renderer_text, TRUE);
    gtk_tree_view_column_add_attribute(column, renderer_check, "active", COL_CHECK);
    gtk_tree_view_column_add_attribute(column, renderer_text, "text", COL_NAME);
    g_object_set(renderer_check, "activatable", TRUE, NULL);
    gtk_tree_view_append_column(tree_view, column);
    g_signal_connect(renderer_check, "toggled", G_CALLBACK(_gtk_cb_cell_toggled), store);
}

// 由於你上傳的真實 main.ui 第二頁目前是空白的 GtkGrid (P2)，
// 我們在程式啟動時動態幫你在裡面生成一個精美的 TextView 容器來顯示日誌！
void _helper_build_log_view_dynamically(GtkBuilder *builder) {
    GtkGrid *grid_p2 = GTK_GRID(gtk_builder_get_object(builder, "P2")); [cite: 47]
    if (!grid_p2) return;

    // 建立滾動視窗與文字視窗
    GtkWidget *scrolled_window = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *text_view = gtk_text_view_new();
    
    gtk_text_view_set_editable(GTK_TEXT_VIEW(text_view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(text_view), TRUE);
    gui_text_buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view));

    // 讓元件填滿整個分頁
    gtk_widget_set_hexpand(scrolled_window, TRUE);
    gtk_widget_set_vexpand(scrolled_window, TRUE);
    
    gtk_container_add(GTK_CONTAINER(scrolled_window), text_view);
    gtk_grid_attach(grid_p2, scrolled_window, 0, 0, 3, 3); // 置入你 ui 檔案的 P2 網格中 
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    
    GtkBuilder *builder = gtk_builder_new_from_file("./client/gui/main.ui");
    GtkWidget *window = GTK_WIDGET(gtk_builder_get_object(builder, "UCSB")); [cite: 1]
    
    // 1. 動態建立日誌 UI 區塊並向 common 日誌模組註冊秘密通道
    _helper_build_log_view_dynamically(builder);
    register_gui_log_hook(_backend_log_to_gtk_view);
    
    ucsb_core_log("SYSTEM", "==========================================");
    ucsb_core_log("SYSTEM", " UCSB 系統圖形化核心啟動成功！");
    ucsb_core_log("SYSTEM", "==========================================");

    // 2. 建立路由頁面的資料模型 [cite: 46]
    GtkTreeView *tree_devices = GTK_TREE_VIEW(gtk_builder_get_object(builder, "tree_devices")); [cite: 13]
    GtkTreeView *tree_apps = GTK_TREE_VIEW(gtk_builder_get_object(builder, "tree_apps")); [cite: 26]
    GtkListStore *device_store = gtk_list_store_new(NUM_COLS, G_TYPE_BOOLEAN, G_TYPE_STRING);
    GtkListStore *app_store = gtk_list_store_new(NUM_COLS, G_TYPE_BOOLEAN, G_TYPE_STRING);
    
    g_object_set_data(G_OBJECT(device_store), "type", "devices");
    g_object_set_data(G_OBJECT(app_store), "type", "apps");
    
    gtk_tree_view_set_model(tree_devices, GTK_TREE_MODEL(device_store));
    gtk_tree_view_set_model(tree_apps, GTK_TREE_MODEL(app_store));
    
    _helper_init_tree(tree_devices, device_store, "網內設備 (單選)");
    _helper_init_tree(tree_apps, app_store, "配置目標軟體 (複選)");
    
    // 變灰並停用設備欄頂部的全選按鈕 [cite: 8]
    gtk_widget_set_sensitive(GTK_WIDGET(gtk_builder_get_object(builder, "chk_all_devices")), FALSE); [cite: 8]

    // 塞入測試假數據
    GtkTreeIter iter;
    gtk_list_store_append(device_store, &iter); gtk_list_store_set(device_store, &iter, COL_CHECK, FALSE, COL_NAME, "🖥️ Desktop_Arch", -1);
    gtk_list_store_append(device_store, &iter); gtk_list_store_set(device_store, &iter, COL_CHECK, FALSE, COL_NAME, "💻 Laptop_Arch", -1);
    
    gtk_list_store_append(app_store, &iter); gtk_list_store_set(app_store, &iter, COL_CHECK, FALSE, COL_NAME, "📄 Vim Config (.vimrc)", -1);
    gtk_list_store_append(app_store, &iter); gtk_list_store_set(app_store, &iter, COL_CHECK, FALSE, COL_NAME, "📄 Zsh Config (.zshrc)", -1);
    gtk_list_store_append(app_store, &iter); gtk_list_store_set(app_store, &iter, COL_CHECK, FALSE, COL_NAME, "📄 Tmux Config (.tmux.conf)", -1);
    
    // 3. 綁定按鈕點擊與全選事件 [cite: 21, 35, 38, 42]
    g_signal_connect(gtk_builder_get_object(builder, "chk_all_apps"), "toggled", G_CALLBACK(_gtk_cb_chk_all_toggled), app_store); [cite: 21]
    g_signal_connect(gtk_builder_get_object(builder, "btn_upload"), "clicked", G_CALLBACK(_gtk_cb_action_clicked), builder); [cite: 35]
    g_signal_connect(gtk_builder_get_object(builder, "btn_download"), "clicked", G_CALLBACK(_gtk_cb_action_clicked), builder); [cite: 38]
    g_signal_connect(gtk_builder_get_object(builder, "btn_apply"), "clicked", G_CALLBACK(_gtk_cb_action_clicked), builder); [cite: 42]
    
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    gtk_widget_show_all(window);
    
    ucsb_core_log("SYSTEM", "全域日誌重導向成功，等待用戶操作。");
    gtk_main();
    return 0;
}