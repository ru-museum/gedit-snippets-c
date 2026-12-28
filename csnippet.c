#include <glib.h>
#include <glib/gstdio.h>
#include <gtk/gtk.h>
#include <gdk/gdkkeysyms.h>
#include <gtksourceview/gtksource.h>
#include <libpeas/peas.h>
#include <gedit/gedit-app.h>
#include <gedit/gedit-app-activatable.h>
#include <gedit/gedit-window.h>
#include <gedit/gedit-window-activatable.h>
#include <gedit/gedit-view.h>
#include <gedit/gedit-view-activatable.h>
#include <gedit/gedit-document.h>
#include <gedit/gedit-menu-extension.h>
#include <string.h>

/* =========================================================================
 * 共通：スニペット保存ファイルのパス取得と検索ロジック
 * ========================================================================= */

static gchar *get_snippets_file_path(void) {
    const gchar *config_dir = g_get_user_config_dir();
    return g_build_filename(config_dir, "gedit", "c-snippets", "snippets.ini", NULL);
}

/* トリガー文字列と現在の言語IDに一致するスニペット本文を検索（要 g_free） */
static gchar *lookup_snippet_content(const gchar *trigger, const gchar *current_lang_id) {
    if (trigger == NULL || trigger[0] == '\0') {
        return NULL;
    }

    gchar *filepath = get_snippets_file_path();
    GKeyFile *keyfile = g_key_file_new();
    gchar *global_match = NULL;
    gchar *lang_match = NULL;

    if (g_key_file_load_from_file(keyfile, filepath, G_KEY_FILE_NONE, NULL)) {
        gsize length = 0;
        gchar **groups = g_key_file_get_groups(keyfile, &length);

        for (gsize i = 0; i < length; i++) {
            gchar *name = g_key_file_get_string(keyfile, groups[i], "name", NULL);
            if (g_strcmp0(name, trigger) == 0) {
                gchar *lang = g_key_file_get_string(keyfile, groups[i], "language", NULL);
                gchar *content = g_key_file_get_string(keyfile, groups[i], "content", NULL);

                if (lang == NULL || lang[0] == '\0' || g_ascii_strcasecmp(lang, "Global") == 0) {
                    if (global_match == NULL) {
                        global_match = g_strdup(content);
                    }
                } else if (current_lang_id != NULL && g_ascii_strcasecmp(lang, current_lang_id) == 0) {
                    if (lang_match == NULL) {
                        lang_match = g_strdup(content);
                    }
                }

                g_free(lang);
                g_free(content);
            }
            g_free(name);

            if (lang_match != NULL) {
                break;
            }
        }
        g_strfreev(groups);
    }

    g_key_file_free(keyfile);
    g_free(filepath);

    if (lang_match != NULL) {
        g_free(global_match);
        return lang_match;
    }
    return global_match;
}

/* ショートカットキー（keyval + state）に一致するスニペット本文を検索（要 g_free） */
static gchar *lookup_snippet_by_shortcut(guint keyval, GdkModifierType state, const gchar *current_lang_id) {
    gchar *filepath = get_snippets_file_path();
    GKeyFile *keyfile = g_key_file_new();
    gchar *global_match = NULL;
    gchar *lang_match = NULL;

    GdkModifierType modifiers = gtk_accelerator_get_default_mod_mask();
    guint clean_keyval = gdk_keyval_to_lower(keyval);
    GdkModifierType clean_state = state & modifiers;

    if (g_key_file_load_from_file(keyfile, filepath, G_KEY_FILE_NONE, NULL)) {
        gsize length = 0;
        gchar **groups = g_key_file_get_groups(keyfile, &length);

        for (gsize i = 0; i < length; i++) {
            gchar *shortcut = g_key_file_get_string(keyfile, groups[i], "shortcut", NULL);
            if (shortcut != NULL && shortcut[0] != '\0') {
                guint accel_key = 0;
                GdkModifierType accel_mods = 0;
                gtk_accelerator_parse(shortcut, &accel_key, &accel_mods);

                if (accel_key != 0 &&
                    gdk_keyval_to_lower(accel_key) == clean_keyval &&
                    accel_mods == clean_state) {

                    gchar *lang = g_key_file_get_string(keyfile, groups[i], "language", NULL);
                    gchar *content = g_key_file_get_string(keyfile, groups[i], "content", NULL);

                    if (lang == NULL || lang[0] == '\0' || g_ascii_strcasecmp(lang, "Global") == 0) {
                        if (global_match == NULL) {
                            global_match = g_strdup(content);
                        }
                    } else if (current_lang_id != NULL && g_ascii_strcasecmp(lang, current_lang_id) == 0) {
                        if (lang_match == NULL) {
                            lang_match = g_strdup(content);
                        }
                    }

                    g_free(lang);
                    g_free(content);
                }
            }
            g_free(shortcut);

            if (lang_match != NULL) {
                break;
            }
        }
        g_strfreev(groups);
    }

    g_key_file_free(keyfile);
    g_free(filepath);

    if (lang_match != NULL) {
        g_free(global_match);
        return lang_match;
    }
    return global_match;
}

/* =========================================================================
 * 1. AppActivatable（ツールメニューへの「Manage Snippets」追加）
 * ========================================================================= */

#define C_TYPE_SNIPPET_APP_PLUGIN (c_snippet_app_plugin_get_type())
G_DECLARE_FINAL_TYPE(CSnippetAppPlugin, c_snippet_app_plugin, C, SNIPPET_APP_PLUGIN, PeasExtensionBase)

struct _CSnippetAppPlugin {
    PeasExtensionBase parent_instance;
    GeditApp *app;
    GeditMenuExtension *menu_ext;
};

enum {
    APP_PROP_0,
    APP_PROP_APP
};

static void gedit_app_activatable_iface_init(GeditAppActivatableInterface *iface);

G_DEFINE_DYNAMIC_TYPE_EXTENDED(
    CSnippetAppPlugin,
    c_snippet_app_plugin,
    PEAS_TYPE_EXTENSION_BASE,
    0,
    G_IMPLEMENT_INTERFACE_DYNAMIC(GEDIT_TYPE_APP_ACTIVATABLE,
                                  gedit_app_activatable_iface_init)
)

static void c_snippet_app_plugin_activate(GeditAppActivatable *activatable) {
    CSnippetAppPlugin *plugin = C_SNIPPET_APP_PLUGIN(activatable);

    plugin->menu_ext = gedit_app_activatable_extend_menu(activatable, "tools-section");
    if (plugin->menu_ext != NULL) {
        GMenuItem *item = g_menu_item_new("Manage Snippets", "win.manage-snippets");
        gedit_menu_extension_append_menu_item(plugin->menu_ext, item);
        g_object_unref(item);
    }
}

static void c_snippet_app_plugin_deactivate(GeditAppActivatable *activatable) {
    CSnippetAppPlugin *plugin = C_SNIPPET_APP_PLUGIN(activatable);
    g_clear_object(&plugin->menu_ext);
}

static void gedit_app_activatable_iface_init(GeditAppActivatableInterface *iface) {
    iface->activate = c_snippet_app_plugin_activate;
    iface->deactivate = c_snippet_app_plugin_deactivate;
}

static void c_snippet_app_plugin_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec) {
    CSnippetAppPlugin *plugin = C_SNIPPET_APP_PLUGIN(object);
    switch (prop_id) {
        case APP_PROP_APP:
            plugin->app = GEDIT_APP(g_value_dup_object(value));
            break;
        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

static void c_snippet_app_plugin_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec) {
    CSnippetAppPlugin *plugin = C_SNIPPET_APP_PLUGIN(object);
    switch (prop_id) {
        case APP_PROP_APP:
            g_value_set_object(value, plugin->app);
            break;
        default:
            G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
            break;
    }
}

static void c_snippet_app_plugin_dispose(GObject *object) {
    CSnippetAppPlugin *plugin = C_SNIPPET_APP_PLUGIN(object);
    g_clear_object(&plugin->menu_ext);
    g_clear_object(&plugin->app);
    G_OBJECT_CLASS(c_snippet_app_plugin_parent_class)->dispose(object);
}

static void c_snippet_app_plugin_init(CSnippetAppPlugin *plugin) {
    plugin->app = NULL;
    plugin->menu_ext = NULL;
}

static void c_snippet_app_plugin_class_init(CSnippetAppPluginClass *klass) {
    GObjectClass *object_class = G_OBJECT_CLASS(klass);
    object_class->set_property = c_snippet_app_plugin_set_property;
    object_class->get_property = c_snippet_app_plugin_get_property;
    object_class->dispose = c_snippet_app_plugin_dispose;

    g_object_class_override_property(object_class, APP_PROP_APP, "app");
}

static void c_snippet_app_plugin_class_finalize(CSnippetAppPluginClass *klass) {
}

/* =========================================================================
 * 2. WindowActivatable（Snippets Manager ダイアログUI・検索・インポート/エクスポート）
 * ========================================================================= */

#define C_TYPE_SNIPPET_WINDOW_PLUGIN (c_snippet_window_plugin_get_type())
G_DECLARE_FINAL_TYPE(CSnippetWindowPlugin, c_snippet_window_plugin, C, SNIPPET_WINDOW_PLUGIN, PeasExtensionBase)

struct _CSnippetWindowPlugin {
    PeasExtensionBase parent_instance;
    GeditWindow *window;
    GSimpleAction *manage_action;
};

enum {
    WIN_PROP_0,
    WIN_PROP_WINDOW
};

enum {
    COL_NAME = 0,
    COL_LANG,
    COL_SHORTCUT,
    COL_CONTENT,
    NUM_COLS
};

typedef struct {
    GtkWindow *parent_window;
    GtkListStore *store;
    GtkTreeModelFilter *filter_model;
    GtkTreeView *tree_view;
    GtkTreeSelection *selection;
    GtkComboBoxText *filter_combo;
    GtkSearchEntry *search_entry;
    GtkComboBoxText *lang_combo;
    GtkWidget *shortcut_button;
    GtkWidget *shortcut_clear_btn;
    gboolean is_capturing_shortcut;
    GtkSourceView *text_view;
    GtkSourceBuffer *text_buffer;
    GtkWidget *remove_button;
    gboolean is_updating;
    gboolean is_rebuilding_filter;
    gboolean is_closing;             /* 追加：ダイアログ終了処理中フラグ */
} ManagerDialogData;

static void gedit_window_activatable_iface_init(GeditWindowActivatableInterface *iface);

G_DEFINE_DYNAMIC_TYPE_EXTENDED(
    CSnippetWindowPlugin,
    c_snippet_window_plugin,
    PEAS_TYPE_EXTENSION_BASE,
    0,
    G_IMPLEMENT_INTERFACE_DYNAMIC(GEDIT_TYPE_WINDOW_ACTIVATABLE,

gedit_window_activatable_iface_init)
)

/* 安全にアクティブな GeditWindow を取得するフォールバック */
static GeditWindow *find_active_gedit_window(GeditWindow *candidate) {
	if (GEDIT_IS_WINDOW(candidate)) {
		return candidate;
	}
	GList *toplevels = gtk_window_list_toplevels();
	GeditWindow *found = NULL;
	for (GList *l = toplevels; l != NULL; l = l->next) {
		if (GEDIT_IS_WINDOW(l->data)) {
			found = GEDIT_WINDOW(l->data);
			if (gtk_window_is_active(GTK_WINDOW(found))) {
				break;
			}
		}
	}
	g_list_free(toplevels);
	return found;
}

/* ストアの内容を指定ファイルパスへ INI 形式で保存 */
static gboolean save_snippets_to_specific_file(GtkTreeModel *model, const gchar *filepath) {
	gchar *dirpath = g_path_get_dirname(filepath);
	g_mkdir_with_parents(dirpath, 0755);
	g_free(dirpath);
	GKeyFile *keyfile = g_key_file_new();
	GtkTreeIter iter;
	gboolean valid = gtk_tree_model_get_iter_first(model, &iter);
	int index = 0;
	while (valid) {
		gchar *name = NULL;
		gchar *lang_str = NULL;
		gchar *shortcut = NULL;
		gchar *content = NULL;
		gtk_tree_model_get(model, &iter,
		COL_NAME, &name,
		COL_LANG, &lang_str,
		COL_SHORTCUT, &shortcut,
		COL_CONTENT, &content,
		-1);
		gchar *group_name = g_strdup_printf("snippet_%d", index++);
		g_key_file_set_string(keyfile, group_name, "name", name ? name : "");
		g_key_file_set_string(keyfile, group_name, "language", lang_str ? lang_str : "Global");
		if (shortcut != NULL && shortcut[0] != '\0') {
		g_key_file_set_string(keyfile, group_name, "shortcut", shortcut);
		}
		g_key_file_set_string(keyfile, group_name, "content", content ? content : "");
		g_free(group_name);
		g_free(name);
		g_free(lang_str);
		g_free(shortcut);
		g_free(content);
		valid = gtk_tree_model_iter_next(model, &iter);
	}
	GError *error = NULL;
	gboolean ok = g_key_file_save_to_file(keyfile, filepath, &error);
	if (!ok) {
		g_warning("Failed to save snippets to %s: %s", filepath, error->message);
		g_clear_error(&error);
	}
	g_key_file_free(keyfile);
	return ok;
}

static void save_snippets_to_file(GtkTreeModel *model) {
	gchar *filepath = get_snippets_file_path();
	save_snippets_to_specific_file(model, filepath);
	g_free(filepath);
}

/* 設定ファイルから読み込み（初回起動時はサンプルを自動生成） */
static void load_snippets_from_file(GtkListStore *store) {
gchar *filepath = get_snippets_file_path();
GKeyFile *keyfile = g_key_file_new();
GtkTreeIter iter;
if (g_key_file_load_from_file(keyfile, filepath, G_KEY_FILE_NONE, NULL)) {
	gsize length = 0;
	gchar **groups = g_key_file_get_groups(keyfile, &length);
	for (gsize i = 0; i < length; i++) {
		gchar *name = g_key_file_get_string(keyfile, groups[i], "name", NULL);
		gchar *lang_str = g_key_file_get_string(keyfile, groups[i], "language", NULL);
		gchar *shortcut = g_key_file_get_string(keyfile, groups[i], "shortcut", NULL);
		gchar *content = g_key_file_get_string(keyfile, groups[i], "content", NULL);
		if (name != NULL) {
			gtk_list_store_append(store, &iter);
			gtk_list_store_set(store, &iter,
			COL_NAME, name,
			COL_LANG, (lang_str && lang_str[0] != '\0') ? lang_str : "Global",
			COL_SHORTCUT, shortcut ? shortcut : "",
			COL_CONTENT, content ? content : "",
			-1);
		}
		g_free(name);
		g_free(lang_str);
		g_free(shortcut);
		g_free(content);
	}
	g_strfreev(groups);
	} else {
	gtk_list_store_append(store, &iter);
	gtk_list_store_set(store, &iter,
	COL_NAME, "for",
	COL_LANG, "c",
	COL_SHORTCUT, "",
	COL_CONTENT, "for (${1:int} ${2:i} = 0; ${2:i} < ${3:10}; ${2:i}++) {\n    $0\n}",
	-1);
	gtk_list_store_append(store, &iter);
	gtk_list_store_set(store, &iter,
	COL_NAME, "guard",
	COL_LANG, "c",
	COL_SHORTCUT, "g",
	COL_CONTENT, "#ifndef ${1:${BASENAME_UPPER}_H}\n#define ${1:${BASENAME_UPPER}_H\n\n$0\n\n#endif /* ${1:${BASENAME_UPPER}_H} */",
	-1);
	gtk_list_store_append(store, &iter);
	gtk_list_store_set(store, &iter,
	COL_NAME, "head",
	COL_LANG, "Global",
	COL_SHORTCUT, "",
	COL_CONTENT, "/**\n * @file $FILENAME\n * @author $AUTHOR\n * @date $DATE\n * @brief ${1:Description}\n */\n$0",
	-1);
	}
	g_key_file_free(keyfile);
	g_free(filepath);
}

/* フィルタ判定関数：言語フィルタと検索ボックスの両方に一致するか判定 */
static gboolean snippet_filter_visible_func(GtkTreeModel *model, GtkTreeIter *iter, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	/* 1. 言語フィルタ判定 */
	if (data->filter_combo != NULL) {
		gchar *active_filter = gtk_combo_box_text_get_active_text(data->filter_combo);
		if (active_filter != NULL && g_strcmp0(active_filter, "All") != 0) {
			gchar *row_lang = NULL;
			gtk_tree_model_get(model, iter, COL_LANG, &row_lang, -1);
			gboolean lang_ok = (row_lang != NULL && g_ascii_strcasecmp(row_lang, active_filter) == 0);
			g_free(row_lang);
			g_free(active_filter);
			if (!lang_ok) {
				return FALSE;
			}
		} else {
			g_free(active_filter);
		}
	}

	/* 2. 検索キーワード判定（トリガー名または本文に大文字小文字無視で部分一致） */
	if (data->search_entry != NULL) {
	const gchar *query = gtk_entry_get_text(GTK_ENTRY(data->search_entry));
	if (query != NULL && query[0] != '\0') {
		gchar *q_lower = g_utf8_strdown(query, -1);
		gchar *name = NULL;
		gchar *content = NULL;
		gtk_tree_model_get(model, iter, COL_NAME, &name, COL_CONTENT, &content, -1);
		gchar *n_lower = name ? g_utf8_strdown(name, -1) : g_strdup("");
		gchar *c_lower = content ? g_utf8_strdown(content, -1) : g_strdup("");
		gboolean text_ok = (strstr(n_lower, q_lower) != NULL) || (strstr(c_lower, q_lower) != NULL);
		g_free(n_lower);
		g_free(c_lower);
		g_free(name);
		g_free(content);
		g_free(q_lower);
		if (!text_ok) {
		return FALSE;
		}
		}
	}
	return TRUE;
}

/* Filterドロップダウンを、All + Global + geditの全言語一覧で構築 */
static void rebuild_filter_combo_items(ManagerDialogData *data) {
  if (data->filter_combo == NULL) {
      return;
  }

  data->is_rebuilding_filter = TRUE;
  gchar *prev_selected = gtk_combo_box_text_get_active_text(data->filter_combo);

  GHashTable *seen = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
  GList *langs = NULL;

  /* 1. GtkSourceLanguageManager から gedit が認識する全言語IDを追加 */
  GtkSourceLanguageManager *lm = gtk_source_language_manager_get_default();
  if (lm != NULL) {
      const gchar * const *lang_ids = gtk_source_language_manager_get_language_ids(lm);
      for (int i = 0; lang_ids != NULL && lang_ids[i] != NULL; i++) {
          if (!g_hash_table_contains(seen, lang_ids[i])) {
              g_hash_table_insert(seen, g_strdup(lang_ids[i]), GINT_TO_POINTER(1));
              langs = g_list_append(langs, g_strdup(lang_ids[i]));
          }
      }
  }

  /* 2. カスタム言語名がスニペットに存在する場合も漏らさず追加 */
  GtkTreeIter iter;
  gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(data->store), &iter);
  while (valid) {
      gchar *lang_str = NULL;
      gtk_tree_model_get(GTK_TREE_MODEL(data->store), &iter, COL_LANG, &lang_str, -1);
      if (lang_str != NULL && lang_str[0] != '\0' &&
          g_ascii_strcasecmp(lang_str, "Global") != 0 &&
          !g_hash_table_contains(seen, lang_str)) {
          g_hash_table_insert(seen, g_strdup(lang_str), GINT_TO_POINTER(1));
          langs = g_list_append(langs, g_strdup(lang_str));
      }
      g_free(lang_str);
      valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(data->store), &iter);
  }

  langs = g_list_sort(langs, (GCompareFunc)g_ascii_strcasecmp);

  gtk_combo_box_text_remove_all(data->filter_combo);
  gtk_combo_box_text_append_text(data->filter_combo, "All");
  gtk_combo_box_text_append_text(data->filter_combo, "Global");

  gint active_idx = 0;
  if (prev_selected != NULL && g_ascii_strcasecmp(prev_selected, "Global") == 0) {
      active_idx = 1;
  }

  gint current_idx = 2;
  for (GList *l = langs; l != NULL; l = l->next) {
      const gchar *l_name = (const gchar *)l->data;
      gtk_combo_box_text_append_text(data->filter_combo, l_name);
      if (prev_selected != NULL && g_ascii_strcasecmp(l_name, prev_selected) == 0) {
          active_idx = current_idx;
      }
      current_idx++;
  }

  gtk_combo_box_set_active(GTK_COMBO_BOX(data->filter_combo), active_idx);

  g_list_free_full(langs, g_free);
  g_hash_table_destroy(seen);
  g_free(prev_selected);
  data->is_rebuilding_filter = FALSE;
}

/* 言語IDに応じて右エディタの構文ハイライトを切り替える */
static void update_editor_syntax_highlighting(ManagerDialogData *data, const gchar *lang_id) {
	if (data->text_buffer == NULL) {
		return;
	}
	if (lang_id == NULL || lang_id[0] == '\0' || g_ascii_strcasecmp(lang_id, "Global") == 0) {
		gtk_source_buffer_set_language(data->text_buffer, NULL);
		return;
	}
	GtkSourceLanguageManager *lm = gtk_source_language_manager_get_default();
	GtkSourceLanguage *lang = (lm != NULL) ? gtk_source_language_manager_get_language(lm, lang_id) : NULL;
	gtk_source_buffer_set_language(data->text_buffer, lang);
}

/* ショートカットボタンの表示ラベル更新 */
static void update_shortcut_button_label(ManagerDialogData *data, const gchar *accel_str) {
	if (data->shortcut_button == NULL) {
		return;
	}
	if (accel_str == NULL || accel_str[0] == '\0') {
		gtk_button_set_label(GTK_BUTTON(data->shortcut_button), "None (Click to set)");
		if (data->shortcut_clear_btn != NULL) {
			gtk_widget_set_sensitive(data->shortcut_clear_btn, FALSE);
		}
		return;
	}
	guint keyval = 0;
	GdkModifierType mods = 0;
	gtk_accelerator_parse(accel_str, &keyval, &mods);
	if (keyval != 0) {
		gchar *label = gtk_accelerator_get_label(keyval, mods);
		gtk_button_set_label(GTK_BUTTON(data->shortcut_button), label);
		g_free(label);
		if (data->shortcut_clear_btn != NULL) {
			gtk_widget_set_sensitive(data->shortcut_clear_btn, TRUE);
		}
	} else {
		gtk_button_set_label(GTK_BUTTON(data->shortcut_button), "None (Click to set)");
		if (data->shortcut_clear_btn != NULL) {
			gtk_widget_set_sensitive(data->shortcut_clear_btn, FALSE);
		}
	}
}

/* 左リストの選択行が変わったとき：右ペインのUIを更新 */
static void on_selection_changed(GtkTreeSelection *selection, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	if (data == NULL || data->is_closing) return; /* ダイアログ破棄中の再入を防ぐ： Segmentation fault 対策 */
	GtkTreeModel *model = NULL;
	GtkTreeIter filter_iter;
	if (data->is_capturing_shortcut && data->shortcut_button != NULL) {
	gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(data->shortcut_button), FALSE);
	}
	data->is_updating = TRUE;
	if (gtk_tree_selection_get_selected(selection, &model, &filter_iter)) {
		gchar *lang_str = NULL;
		gchar *shortcut = NULL;
		gchar *content = NULL;
		gtk_tree_model_get(model, &filter_iter,
		COL_LANG, &lang_str,
		COL_SHORTCUT, &shortcut,
		COL_CONTENT, &content,
		-1);
		GtkWidget *entry = gtk_bin_get_child(GTK_BIN(data->lang_combo));
		if (GTK_IS_ENTRY(entry)) {
			gtk_entry_set_text(GTK_ENTRY(entry), lang_str ? lang_str : "Global");
		}
		update_shortcut_button_label(data, shortcut);
		update_editor_syntax_highlighting(data, lang_str);
		gtk_text_buffer_set_text(GTK_TEXT_BUFFER(data->text_buffer), content ? content : "", -1);
		gtk_widget_set_sensitive(GTK_WIDGET(data->lang_combo), TRUE);
		gtk_widget_set_sensitive(data->shortcut_button, TRUE);
		gtk_widget_set_sensitive(GTK_WIDGET(data->text_view), TRUE);
		gtk_widget_set_sensitive(data->remove_button, TRUE);
		g_free(lang_str);
		g_free(shortcut);
		g_free(content);
	} else {
		GtkWidget *entry = gtk_bin_get_child(GTK_BIN(data->lang_combo));
		if (GTK_IS_ENTRY(entry)) {
		gtk_entry_set_text(GTK_ENTRY(entry), "");
		}
		update_shortcut_button_label(data, NULL);
		update_editor_syntax_highlighting(data, NULL);
		gtk_text_buffer_set_text(GTK_TEXT_BUFFER(data->text_buffer), "", -1);
		gtk_widget_set_sensitive(GTK_WIDGET(data->lang_combo), FALSE);
		gtk_widget_set_sensitive(data->shortcut_button, FALSE);
		gtk_widget_set_sensitive(data->shortcut_clear_btn, FALSE);
		gtk_widget_set_sensitive(GTK_WIDGET(data->text_view), FALSE);
		gtk_widget_set_sensitive(data->remove_button, FALSE);
	}
	data->is_updating = FALSE;
}

/* Filter ドロップダウン変更時 */
static void on_filter_combo_changed(GtkComboBox *combo, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	if (data->is_rebuilding_filter) {
		return;
	}
	gtk_tree_model_filter_refilter(data->filter_model);
	GtkTreePath *first_path = gtk_tree_path_new_first();
	gtk_tree_selection_select_path(data->selection, first_path);
	gtk_tree_path_free(first_path);
}

/* 検索ボックス変更時 */
static void on_search_changed(GtkSearchEntry *entry, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	gtk_tree_model_filter_refilter(data->filter_model);
	GtkTreePath *first_path = gtk_tree_path_new_first();
	gtk_tree_selection_select_path(data->selection, first_path);
	gtk_tree_path_free(first_path);
}

/* Target Language の変更をストアへ確定保存 */
static void commit_target_language(ManagerDialogData *data) {
	if (data == NULL || data->is_updating || data->is_closing) return; /* ダイアログ破棄中の再入を防ぐ： Segmentation fault 対策 */
	if (data->is_updating) {
		return;
	}
	GtkTreeIter filter_iter, child_iter;
	if (!gtk_tree_selection_get_selected(data->selection, NULL, &filter_iter)) {
		return;
	}
	GtkWidget *entry = gtk_bin_get_child(GTK_BIN(data->lang_combo));
	if (!GTK_IS_ENTRY(entry)) {
		return;
	}
	const gchar *raw_text = gtk_entry_get_text(GTK_ENTRY(entry));
	gchar *trimmed = g_strstrip(g_strdup(raw_text ? raw_text : ""));
	const gchar *final_lang = (trimmed[0] != '\0') ? trimmed : "Global";
	gtk_tree_model_filter_convert_iter_to_child_iter(data->filter_model, &child_iter, &filter_iter);
	gchar *old_lang = NULL;
	gtk_tree_model_get(GTK_TREE_MODEL(data->store), &child_iter, COL_LANG, &old_lang, -1);
	if (g_strcmp0(old_lang, final_lang) != 0) {
		data->is_updating = TRUE;
		gtk_list_store_set(data->store, &child_iter, COL_LANG, final_lang, -1);
		update_editor_syntax_highlighting(data, final_lang);
		data->is_updating = FALSE;
		rebuild_filter_combo_items(data);
		gtk_tree_model_filter_refilter(data->filter_model);
	}
	g_free(old_lang);
	g_free(trimmed);
}

static void on_lang_combo_changed(GtkComboBox *combo, gpointer user_data) {
	if (gtk_combo_box_get_active(combo) >= 0) {
		commit_target_language((ManagerDialogData *)user_data);
	}
}

static gboolean on_lang_entry_focus_out(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
	commit_target_language((ManagerDialogData *)user_data);
	return FALSE;
}

static void on_lang_entry_activate(GtkEntry *entry, gpointer user_data) {
	commit_target_language((ManagerDialogData *)user_data);
}

/* ショートカット設定操作 */
static void apply_shortcut_to_selected_row(ManagerDialogData *data, const gchar *accel_str) {
	GtkTreeIter filter_iter, child_iter;
	if (!gtk_tree_selection_get_selected(data->selection, NULL, &filter_iter)) {
		return;
	}
	gtk_tree_model_filter_convert_iter_to_child_iter(data->filter_model, &child_iter, &filter_iter);
	data->is_updating = TRUE;
	gtk_list_store_set(data->store, &child_iter, COL_SHORTCUT, accel_str ? accel_str : "", -1);
	data->is_updating = FALSE;
	update_shortcut_button_label(data, accel_str);
}

static void on_shortcut_button_toggled(GtkToggleButton *btn, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	if (gtk_toggle_button_get_active(btn)) {
		data->is_capturing_shortcut = TRUE;
		gtk_button_set_label(GTK_BUTTON(btn), "Press shortcut keys... (Esc to cancel)");
	} else {
		data->is_capturing_shortcut = FALSE;
		GtkTreeIter filter_iter;
		if (gtk_tree_selection_get_selected(data->selection, NULL, &filter_iter)) {
			gchar *cur_accel = NULL;
			gtk_tree_model_get(GTK_TREE_MODEL(data->filter_model), &filter_iter, COL_SHORTCUT, &cur_accel, -1);
			update_shortcut_button_label(data, cur_accel);
			g_free(cur_accel);
		}
	}
}

static gboolean on_shortcut_button_key_press(GtkWidget *widget, GdkEventKey *event, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	if (!data->is_capturing_shortcut) {
		return FALSE;
	}
	if (event->is_modifier) {
		return TRUE;
	}
	GdkModifierType modifiers = gtk_accelerator_get_default_mod_mask();
	GdkModifierType clean_mods = event->state & modifiers;
	if (clean_mods == 0 && event->keyval == GDK_KEY_Escape) {
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(widget), FALSE);
		return TRUE;
	}
	if (clean_mods == 0 && (event->keyval == GDK_KEY_BackSpace || event->keyval == GDK_KEY_Delete)) {
		apply_shortcut_to_selected_row(data, "");
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(widget), FALSE);
		return TRUE;
	}
	if (gtk_accelerator_valid(event->keyval, clean_mods)) {
		gchar *accel_name = gtk_accelerator_name(event->keyval, clean_mods);
		apply_shortcut_to_selected_row(data, accel_name);
		g_free(accel_name);
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(widget), FALSE);
	}
	return TRUE;
}

static gboolean on_shortcut_button_focus_out(GtkWidget *widget, GdkEvent *event, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	if (data->is_capturing_shortcut) {
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(widget), FALSE);
	}
	return FALSE;
}

static void on_shortcut_clear_clicked(GtkButton *btn, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	apply_shortcut_to_selected_row(data, "");
}

/* スニペット本文編集時のストア反映 */
static void on_text_buffer_changed(GtkTextBuffer *buffer, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	if (data == NULL || data->is_updating || data->is_closing) return; /* ダイアログ破棄中の再入を防ぐ： Segmentation fault 対策 */
	if (data->is_updating) {
		return;
	}
	GtkTreeIter filter_iter, child_iter;
	if (gtk_tree_selection_get_selected(data->selection, NULL, &filter_iter)) {
		GtkTextIter start, end;
		gtk_text_buffer_get_bounds(buffer, &start, &end);
		gchar *text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
		gtk_tree_model_filter_convert_iter_to_child_iter(data->filter_model, &child_iter, &filter_iter);
		gtk_list_store_set(data->store, &child_iter, COL_CONTENT, text, -1);
		g_free(text);
	}
}

/* トリガー名インライン編集完了時 */
static void on_trigger_cell_edited(GtkCellRendererText *cell, gchar *path_string, gchar *new_text, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	if (new_text == NULL || new_text[0] == '\0') {
		return;
	}
	GtkTreePath *filter_path = gtk_tree_path_new_from_string(path_string);
	GtkTreeIter filter_iter, child_iter;
	if (gtk_tree_model_get_iter(GTK_TREE_MODEL(data->filter_model), &filter_iter, filter_path)) {
		gtk_tree_model_filter_convert_iter_to_child_iter(data->filter_model, &child_iter, &filter_iter);
		gtk_list_store_set(data->store, &child_iter, COL_NAME, new_text, -1);
	}
	gtk_tree_path_free(filter_path);
}

/* 新規スニペット追加 (+) */
static void on_add_button_clicked(GtkButton *button, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	GtkTreeIter child_iter;
	gchar *active_filter = gtk_combo_box_text_get_active_text(data->filter_combo);
	const gchar *initial_lang = (active_filter != NULL && g_strcmp0(active_filter, "All") != 0)
	? active_filter : "Global";
	gtk_list_store_append(data->store, &child_iter);
	gtk_list_store_set(data->store, &child_iter,
	COL_NAME, "new_trigger",
	COL_LANG, initial_lang,
	COL_SHORTCUT, "",
	COL_CONTENT, "/* Type snippet content here */\n$0",
	-1);
	g_free(active_filter);
	rebuild_filter_combo_items(data);

  GtkTreePath *child_path = gtk_tree_model_get_path(GTK_TREE_MODEL(data->store), &child_iter);
  if (child_path != NULL) {
      GtkTreePath *filter_path = gtk_tree_model_filter_convert_child_path_to_path(data->filter_model, child_path);
      if (filter_path != NULL) {
          gtk_tree_selection_select_path(data->selection, filter_path);
          GtkTreeViewColumn *col = gtk_tree_view_get_column(data->tree_view, 0);
          gtk_tree_view_set_cursor(data->tree_view, filter_path, col, TRUE);
          gtk_tree_path_free(filter_path);
      }
      gtk_tree_path_free(child_path);
  }
}

/* スニペット削除 (-) */
static void on_remove_button_clicked(GtkButton *button, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	GtkTreeIter filter_iter, child_iter;
	if (gtk_tree_selection_get_selected(data->selection, NULL, &filter_iter)) {
		gtk_tree_model_filter_convert_iter_to_child_iter(data->filter_model, &child_iter, &filter_iter);
		gtk_list_store_remove(data->store, &child_iter);
		rebuild_filter_combo_items(data);
		gtk_tree_model_filter_refilter(data->filter_model);
	}
}

/* エクスポート処理 */
static void on_export_button_clicked(GtkButton *button, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	GtkWidget *chooser = gtk_file_chooser_dialog_new(
			"Export Snippets",
			data->parent_window,
			GTK_FILE_CHOOSER_ACTION_SAVE,
			"_Cancel", GTK_RESPONSE_CANCEL,
			"_Export", GTK_RESPONSE_ACCEPT,
			NULL
		);
	gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(chooser), TRUE);
	gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(chooser), "c-snippets-backup.ini");
	if (gtk_dialog_run(GTK_DIALOG(chooser)) == GTK_RESPONSE_ACCEPT) {
		gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
		if (filename != NULL) {
			save_snippets_to_specific_file(GTK_TREE_MODEL(data->store), filename);
			g_free(filename);
		}
	}
	gtk_widget_destroy(chooser);
}

/* インポート処理（同一 Trigger + Language は上書きマージ） */
static void on_import_button_clicked(GtkButton *button, gpointer user_data) {
	ManagerDialogData *data = (ManagerDialogData *)user_data;
	GtkWidget *chooser = gtk_file_chooser_dialog_new(
		"Import Snippets",
		data->parent_window,
		GTK_FILE_CHOOSER_ACTION_OPEN,
		"_Cancel", GTK_RESPONSE_CANCEL,
		"_Import", GTK_RESPONSE_ACCEPT,
		NULL
	);
	GtkFileFilter *filter = gtk_file_filter_new();
	gtk_file_filter_set_name(filter, "Snippet INI files (.ini)");
	gtk_file_filter_add_pattern(filter, "*.ini");
	gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(chooser), filter);
	if (gtk_dialog_run(GTK_DIALOG(chooser)) == GTK_RESPONSE_ACCEPT) {
	gchar *filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(chooser));
	if (filename != NULL) {
		GKeyFile *keyfile = g_key_file_new();
		if (g_key_file_load_from_file(keyfile, filename, G_KEY_FILE_NONE, NULL)) {
				gsize length = 0;
				gchar **groups = g_key_file_get_groups(keyfile, &length);
				for (gsize i = 0; i < length; i++) {
					gchar *name = g_key_file_get_string(keyfile, groups[i], "name", NULL);
					gchar *lang_str = g_key_file_get_string(keyfile, groups[i], "language", NULL);
					gchar *shortcut = g_key_file_get_string(keyfile, groups[i], "shortcut", NULL);
					gchar *content = g_key_file_get_string(keyfile, groups[i], "content", NULL);
					if (name != NULL && name[0] != '\0') {
						const gchar *target_lang = (lang_str != NULL && lang_str[0] != '\0') ? lang_str : "Global";
						const gchar *target_sc = (shortcut != NULL) ? shortcut : "";
						const gchar *target_content = (content != NULL) ? content : "";
						GtkTreeIter iter;
						gboolean valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(data->store), &iter);
						gboolean updated = FALSE;
						while (valid) {
							gchar *ex_name = NULL;
							gchar *ex_lang = NULL;
							gtk_tree_model_get(GTK_TREE_MODEL(data->store), &iter,
							COL_NAME, &ex_name, COL_LANG, &ex_lang, -1);
							if (g_strcmp0(ex_name, name) == 0 &&
							g_ascii_strcasecmp(ex_lang ? ex_lang : "Global", target_lang) == 0) {
								gtk_list_store_set(data->store, &iter,
								COL_SHORTCUT, target_sc,
								COL_CONTENT, target_content,
								-1);
								updated = TRUE;
								g_free(ex_name);
								g_free(ex_lang);
								break;
							}
							g_free(ex_name);
							g_free(ex_lang);
							valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(data->store), &iter);
						}
						if (!updated) {
							gtk_list_store_append(data->store, &iter);
							gtk_list_store_set(data->store, &iter,
							COL_NAME, name,
							COL_LANG, target_lang,
							COL_SHORTCUT, target_sc,
							COL_CONTENT, target_content,
							-1);
						}
					}
					g_free(name);
					g_free(lang_str);
					g_free(shortcut);
					g_free(content);
				}
				g_strfreev(groups);
				rebuild_filter_combo_items(data);
				gtk_tree_model_filter_refilter(data->filter_model);
			}
			g_key_file_free(keyfile);
			g_free(filename);
		}
	}
	gtk_widget_destroy(chooser);
}

/* Snippets Manager ダイアログ構築と表示 */
static void show_snippets_manager_dialog(GeditWindow *parent_window) {
	GtkWindow *transient_parent = GTK_IS_WINDOW(parent_window) ? GTK_WINDOW(parent_window) : NULL;
	GtkWidget *dialog = gtk_dialog_new_with_buttons(
		"Snippets Manager",
		transient_parent,
		GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
		"_Close", GTK_RESPONSE_CLOSE,
		NULL
	);
	gtk_window_set_default_size(GTK_WINDOW(dialog), 840, 540);
	GtkWidget *content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
	gtk_container_set_border_width(GTK_CONTAINER(content_area), 10);
	ManagerDialogData dialog_data = { 0 };
	dialog_data.parent_window = GTK_WINDOW(dialog);
	/* ベースデータストアとフィルタモデル */
	dialog_data.store = gtk_list_store_new(NUM_COLS, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
	load_snippets_from_file(dialog_data.store);
	dialog_data.filter_model = GTK_TREE_MODEL_FILTER(
	gtk_tree_model_filter_new(GTK_TREE_MODEL(dialog_data.store), NULL)
	);
	gtk_tree_model_filter_set_visible_func(
	dialog_data.filter_model, snippet_filter_visible_func, &dialog_data, NULL
	);
	GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
	gtk_paned_set_position(GTK_PANED(paned), 310);
	gtk_box_pack_start(GTK_BOX(content_area), paned, TRUE, TRUE, 0);
	/* ---------- 左ペイン：フィルタ・検索・スニペット一覧・ツールバー ---------- */
	GtkWidget *vbox_left = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
	gtk_paned_pack1(GTK_PANED(paned), vbox_left, FALSE, FALSE);
	GtkWidget *hbox_filter = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
	GtkWidget *filter_label = gtk_label_new("Filter:");
	GtkWidget *filter_combo = gtk_combo_box_text_new();
	dialog_data.filter_combo = GTK_COMBO_BOX_TEXT(filter_combo);
	rebuild_filter_combo_items(&dialog_data);
	gtk_box_pack_start(GTK_BOX(hbox_filter), filter_label, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(hbox_filter), filter_combo, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(vbox_left), hbox_filter, FALSE, FALSE, 0);
	/* リアルタイム検索ボックス */
	GtkWidget *search_entry = gtk_search_entry_new();
	gtk_entry_set_placeholder_text(GTK_ENTRY(search_entry), "Search trigger or content...");
	dialog_data.search_entry = GTK_SEARCH_ENTRY(search_entry);
	gtk_box_pack_start(GTK_BOX(vbox_left), search_entry, FALSE, FALSE, 0);
	GtkWidget *scrolled_left = gtk_scrolled_window_new(NULL, NULL);
	gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_left), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
	gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(scrolled_left), GTK_SHADOW_IN);
	gtk_box_pack_start(GTK_BOX(vbox_left), scrolled_left, TRUE, TRUE, 0);
	GtkWidget *tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(dialog_data.filter_model));
	dialog_data.tree_view = GTK_TREE_VIEW(tree_view);
	gtk_container_add(GTK_CONTAINER(scrolled_left), tree_view);
	/* 列1: Trigger */
	GtkCellRenderer *renderer_name = gtk_cell_renderer_text_new();
	g_object_set(renderer_name, "editable", TRUE, NULL);
	g_signal_connect(renderer_name, "edited", G_CALLBACK(on_trigger_cell_edited), &dialog_data);
	GtkTreeViewColumn *col_name = gtk_tree_view_column_new_with_attributes("Trigger", renderer_name, "text", COL_NAME, NULL);
	gtk_tree_view_column_set_expand(col_name, TRUE);
	gtk_tree_view_append_column(GTK_TREE_VIEW(tree_view), col_name);
	/* 列2: Language */
	GtkCellRenderer *renderer_lang = gtk_cell_renderer_text_new();
	GtkTreeViewColumn *col_lang = gtk_tree_view_column_new_with_attributes("Language", renderer_lang, "text", COL_LANG, NULL);
	gtk_tree_view_append_column(GTK_TREE_VIEW(tree_view), col_lang);
	/* 下部ツールバー（追加 / 削除 / インポート / エクスポート） */
	GtkWidget *toolbar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
	GtkWidget *add_btn = gtk_button_new_from_icon_name("list-add-symbolic", GTK_ICON_SIZE_BUTTON);
	gtk_widget_set_tooltip_text(add_btn, "Add new snippet");
	GtkWidget *rem_btn = gtk_button_new_from_icon_name("list-remove-symbolic", GTK_ICON_SIZE_BUTTON);
	gtk_widget_set_tooltip_text(rem_btn, "Remove selected snippet");
	gtk_widget_set_sensitive(rem_btn, FALSE);
	dialog_data.remove_button = rem_btn;
	GtkWidget *import_btn = gtk_button_new_from_icon_name("document-open-symbolic", GTK_ICON_SIZE_BUTTON);
	gtk_widget_set_tooltip_text(import_btn, "Import snippets from INI file");
	GtkWidget *export_btn = gtk_button_new_from_icon_name("document-save-as-symbolic", GTK_ICON_SIZE_BUTTON);
	gtk_widget_set_tooltip_text(export_btn, "Export all snippets to INI file");
	gtk_box_pack_start(GTK_BOX(toolbar), add_btn, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(toolbar), rem_btn, FALSE, FALSE, 0);
	gtk_box_pack_end(GTK_BOX(toolbar), export_btn, FALSE, FALSE, 0);
	gtk_box_pack_end(GTK_BOX(toolbar), import_btn, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(vbox_left), toolbar, FALSE, FALSE, 0);
	/* ---------- 右ペイン：言語・ショートカット・構文ハイライト対応エディタ ---------- */
	GtkWidget *vbox_right = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
	gtk_paned_pack2(GTK_PANED(paned), vbox_right, TRUE, FALSE);
	/* Target Language 選択行 */
	GtkWidget *hbox_lang = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
	GtkWidget *lang_label = gtk_label_new("Target Language:");
	GtkWidget *lang_combo = gtk_combo_box_text_new_with_entry();
	dialog_data.lang_combo = GTK_COMBO_BOX_TEXT(lang_combo);
	gtk_widget_set_sensitive(lang_combo, FALSE);
	gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo), "Global");
	GtkSourceLanguageManager *lm = gtk_source_language_manager_get_default();
	if (lm != NULL) {
		const gchar * const *lang_ids = gtk_source_language_manager_get_language_ids(lm);
		for (int i = 0; lang_ids != NULL && lang_ids[i] != NULL; i++) {
			gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(lang_combo), lang_ids[i]);
		}
	}
	gtk_box_pack_start(GTK_BOX(hbox_lang), lang_label, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(hbox_lang), lang_combo, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(vbox_right), hbox_lang, FALSE, FALSE, 0);
	/* Shortcut 設定行 */
	GtkWidget *hbox_shortcut = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
	GtkWidget *shortcut_label = gtk_label_new("Shortcut:");
	GtkWidget *shortcut_btn = gtk_toggle_button_new_with_label("None (Click to set)");
	GtkWidget *clear_btn = gtk_button_new_from_icon_name("edit-clear-symbolic", GTK_ICON_SIZE_BUTTON);
	gtk_widget_set_tooltip_text(clear_btn, "Clear shortcut");
	gtk_widget_set_sensitive(shortcut_btn, FALSE);
	gtk_widget_set_sensitive(clear_btn, FALSE);
	dialog_data.shortcut_button = shortcut_btn;
	dialog_data.shortcut_clear_btn = clear_btn;

	gtk_box_pack_start(GTK_BOX(hbox_shortcut), shortcut_label, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(hbox_shortcut), shortcut_btn, TRUE, TRUE, 0);
	gtk_box_pack_start(GTK_BOX(hbox_shortcut), clear_btn, FALSE, FALSE, 0);
	gtk_box_pack_start(GTK_BOX(vbox_right), hbox_shortcut, FALSE, FALSE, 0);
	/* エディタ見出しラベル「Edit:」 */
	GtkWidget *edit_label = gtk_label_new("Edit:");
	gtk_label_set_xalign(GTK_LABEL(edit_label), 0.0f);
	gtk_box_pack_start(GTK_BOX(vbox_right), edit_label, FALSE, FALSE, 0);

	/* GtkSourceView コードエディタ */
	GtkWidget *scrolled_right = gtk_scrolled_window_new(NULL, NULL);
	gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_right), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
	gtk_scrolled_window_set_shadow_type(GTK_SCROLLED_WINDOW(scrolled_right), GTK_SHADOW_IN);
	gtk_box_pack_start(GTK_BOX(vbox_right), scrolled_right, TRUE, TRUE, 0);
	GtkWidget *text_view = gtk_source_view_new();
	gtk_text_view_set_monospace(GTK_TEXT_VIEW(text_view), TRUE);
	gtk_source_view_set_show_line_numbers(GTK_SOURCE_VIEW(text_view), TRUE);
	gtk_source_view_set_auto_indent(GTK_SOURCE_VIEW(text_view), TRUE);
	gtk_source_view_set_tab_width(GTK_SOURCE_VIEW(text_view), 4);
	gtk_widget_set_sensitive(text_view, FALSE);
	gtk_container_add(GTK_CONTAINER(scrolled_right), text_view);
	dialog_data.text_view = GTK_SOURCE_VIEW(text_view);
	dialog_data.text_buffer = GTK_SOURCE_BUFFER(gtk_text_view_get_buffer(GTK_TEXT_VIEW(text_view)));
	/* gedit 本体のアクティブドキュメントからカラースキームを継承 */
	if (GEDIT_IS_WINDOW(parent_window)) {
		GeditDocument *active_doc = gedit_window_get_active_document(parent_window);
		if (active_doc != NULL && GTK_SOURCE_IS_BUFFER(active_doc)) {
			GtkSourceStyleScheme *scheme = gtk_source_buffer_get_style_scheme(GTK_SOURCE_BUFFER(active_doc));
			if (scheme != NULL) {
				gtk_source_buffer_set_style_scheme(dialog_data.text_buffer, scheme);
			}
		}
	}
	GtkWidget *hint_label = gtk_label_new(
	"Placeholders: $0, $1, ${1:default} (same index mirrors) | "
	"Vars: $DATE, $DATETIME, $YEAR, $FILENAME, $BASENAME, $BASENAME_UPPER, $AUTHOR, $CLIPBOARD, $UUID"
	);
	gtk_label_set_xalign(GTK_LABEL(hint_label), 0.0f);
	gtk_label_set_line_wrap(GTK_LABEL(hint_label), TRUE);
	gtk_box_pack_start(GTK_BOX(vbox_right), hint_label, FALSE, FALSE, 0);
	/* シグナル接続 */
	dialog_data.selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree_view));
	g_signal_connect(dialog_data.selection, "changed", G_CALLBACK(on_selection_changed), &dialog_data);
	g_signal_connect(dialog_data.filter_combo, "changed", G_CALLBACK(on_filter_combo_changed), &dialog_data);
	g_signal_connect(dialog_data.search_entry, "search-changed", G_CALLBACK(on_search_changed), &dialog_data);
	g_signal_connect(dialog_data.lang_combo, "changed", G_CALLBACK(on_lang_combo_changed), &dialog_data);
	GtkWidget *lang_entry = gtk_bin_get_child(GTK_BIN(lang_combo));
	if (GTK_IS_ENTRY(lang_entry)) {
		g_signal_connect(lang_entry, "focus-out-event", G_CALLBACK(on_lang_entry_focus_out), &dialog_data);
		g_signal_connect(lang_entry, "activate", G_CALLBACK(on_lang_entry_activate), &dialog_data);
	}
	g_signal_connect(shortcut_btn, "toggled", G_CALLBACK(on_shortcut_button_toggled), &dialog_data);
	g_signal_connect(shortcut_btn, "key-press-event", G_CALLBACK(on_shortcut_button_key_press), &dialog_data);
	g_signal_connect(shortcut_btn, "focus-out-event", G_CALLBACK(on_shortcut_button_focus_out), &dialog_data);
	g_signal_connect(clear_btn, "clicked", G_CALLBACK(on_shortcut_clear_clicked), &dialog_data);
	g_signal_connect(dialog_data.text_buffer, "changed", G_CALLBACK(on_text_buffer_changed), &dialog_data);
	g_signal_connect(add_btn, "clicked", G_CALLBACK(on_add_button_clicked), &dialog_data);
	g_signal_connect(rem_btn, "clicked", G_CALLBACK(on_remove_button_clicked), &dialog_data);
	g_signal_connect(import_btn, "clicked", G_CALLBACK(on_import_button_clicked), &dialog_data);
	g_signal_connect(export_btn, "clicked", G_CALLBACK(on_export_button_clicked), &dialog_data);
	gtk_widget_show_all(dialog);
	/* 現在編集中のドキュメントの言語をフィルタ初期値に自動セット */
	if (GEDIT_IS_WINDOW(parent_window)) {
		GeditDocument *active_doc = gedit_window_get_active_document(parent_window);
		if (active_doc != NULL && GTK_SOURCE_IS_BUFFER(active_doc)) {
			GtkSourceLanguage *doc_lang = gtk_source_buffer_get_language(GTK_SOURCE_BUFFER(active_doc));
			if (doc_lang != NULL) {
				const gchar *doc_lang_id = gtk_source_language_get_id(doc_lang);
				GtkTreeModel *f_model = gtk_combo_box_get_model(GTK_COMBO_BOX(dialog_data.filter_combo));
				GtkTreeIter f_iter;
				gboolean valid = gtk_tree_model_get_iter_first(f_model, &f_iter);
				int idx = 0;
				while (valid) {
					gchar *item_text = NULL;
					gtk_tree_model_get(f_model, &f_iter, 0, &item_text, -1);
					if (item_text != NULL && g_ascii_strcasecmp(item_text, doc_lang_id) == 0) {
						gtk_combo_box_set_active(GTK_COMBO_BOX(dialog_data.filter_combo), idx);
						g_free(item_text);
						break;
					}
					g_free(item_text);
					valid = gtk_tree_model_iter_next(f_model, &f_iter);
					idx++;
				}
			}
		}
	}
	GtkTreePath *first_path = gtk_tree_path_new_first();
	gtk_tree_selection_select_path(dialog_data.selection, first_path);
	gtk_tree_path_free(first_path);
  gtk_dialog_run(GTK_DIALOG(dialog));

  /* 1. まず編集中の Target Language を確定し、ファイルへ保存（ウィジェット破棄前に実行） */
  if (!dialog_data.is_closing) {
      commit_target_language(&dialog_data);
      save_snippets_to_file(GTK_TREE_MODEL(dialog_data.store));
  }

  /* 2. 終了中フラグを立てて、破棄中のシグナル発火によるダングリングポインタ参照を完全に遮断 */
  dialog_data.is_closing = TRUE;

  if (dialog_data.selection != NULL) {
      g_signal_handlers_disconnect_by_data(dialog_data.selection, &dialog_data);
  }
  if (dialog_data.text_buffer != NULL) {
      g_signal_handlers_disconnect_by_data(dialog_data.text_buffer, &dialog_data);
  }
  if (dialog_data.lang_combo != NULL) {
      g_signal_handlers_disconnect_by_data(dialog_data.lang_combo, &dialog_data);
      GtkWidget *l_entry = gtk_bin_get_child(GTK_BIN(dialog_data.lang_combo));
      if (GTK_IS_WIDGET(l_entry)) {
          g_signal_handlers_disconnect_by_data(l_entry, &dialog_data);
      }
  }
  if (dialog_data.shortcut_button != NULL) {
      g_signal_handlers_disconnect_by_data(dialog_data.shortcut_button, &dialog_data);
  }

  /* 3. モデル参照を解放してから安全にダイアログを破棄 */
  g_object_unref(dialog_data.filter_model);
  g_object_unref(dialog_data.store);

  if (GTK_IS_WIDGET(dialog)) {
      gtk_widget_destroy(dialog);
  }

}

static void on_manage_snippets_activate(GSimpleAction *action, GVariant *parameter, gpointer user_data) {
	CSnippetWindowPlugin *plugin = C_SNIPPET_WINDOW_PLUGIN(user_data);
	GeditWindow *target_window = find_active_gedit_window(plugin->window);
	show_snippets_manager_dialog(target_window);
}

static void c_snippet_window_plugin_activate(GeditWindowActivatable *activatable) {
	CSnippetWindowPlugin *plugin = C_SNIPPET_WINDOW_PLUGIN(activatable);
	plugin->manage_action = g_simple_action_new("manage-snippets", NULL);
	g_signal_connect(plugin->manage_action, "activate", G_CALLBACK(on_manage_snippets_activate), plugin);
	if (G_IS_ACTION_MAP(plugin->window)) {
		g_action_map_add_action(G_ACTION_MAP(plugin->window), G_ACTION(plugin->manage_action));
	}
}

static void c_snippet_window_plugin_deactivate(GeditWindowActivatable *activatable) {
	CSnippetWindowPlugin *plugin = C_SNIPPET_WINDOW_PLUGIN(activatable);
	if (G_IS_ACTION_MAP(plugin->window)) {
		g_action_map_remove_action(G_ACTION_MAP(plugin->window), "manage-snippets");
	}
	g_clear_object(&plugin->manage_action);
}

static void gedit_window_activatable_iface_init(GeditWindowActivatableInterface *iface) {
	iface->activate = c_snippet_window_plugin_activate;
	iface->deactivate = c_snippet_window_plugin_deactivate;
}

static void c_snippet_window_plugin_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec) {
	CSnippetWindowPlugin *plugin = C_SNIPPET_WINDOW_PLUGIN(object);
	switch (prop_id) {
		case WIN_PROP_WINDOW:
			plugin->window = GEDIT_WINDOW(g_value_dup_object(value));
			break;
		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
			break;
	}
}

static void c_snippet_window_plugin_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec) {
	CSnippetWindowPlugin *plugin = C_SNIPPET_WINDOW_PLUGIN(object);
	switch (prop_id) {
		case WIN_PROP_WINDOW:
			g_value_set_object(value, plugin->window);
			break;
		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
			break;
	}
}

static void c_snippet_window_plugin_dispose(GObject *object) {
	CSnippetWindowPlugin *plugin = C_SNIPPET_WINDOW_PLUGIN(object);
	g_clear_object(&plugin->manage_action);
	g_clear_object(&plugin->window);
	G_OBJECT_CLASS(c_snippet_window_plugin_parent_class)->dispose(object);
}

static void c_snippet_window_plugin_init(CSnippetWindowPlugin *plugin) {
	plugin->window = NULL;
	plugin->manage_action = NULL;
}

static void c_snippet_window_plugin_class_init(CSnippetWindowPluginClass *klass) {
	GObjectClass *object_class = G_OBJECT_CLASS(klass);
	object_class->set_property = c_snippet_window_plugin_set_property;
	object_class->get_property = c_snippet_window_plugin_get_property;
	object_class->dispose = c_snippet_window_plugin_dispose;
	g_object_class_override_property(object_class, WIN_PROP_WINDOW, "window");
}

static void c_snippet_window_plugin_class_finalize(CSnippetWindowPluginClass *klass) {
}

/* =========================================================================
 • 	3. ViewActivatable（動的変数・プレースホルダー・ミラーリング・ショートカット展開）
 • ========================================================================= */
#define C_TYPE_SNIPPET_VIEW_PLUGIN (c_snippet_view_plugin_get_type())
G_DECLARE_FINAL_TYPE(CSnippetViewPlugin, c_snippet_view_plugin, C, SNIPPET_VIEW_PLUGIN, PeasExtensionBase)
typedef struct {
	GtkTextMark *start;
	GtkTextMark *end;
} MirrorSpan;
typedef struct {
	gint index;
	GtkTextMark *start;
	GtkTextMark *end;
	GList *mirrors;
} PlaceholderStop;
struct _CSnippetViewPlugin {
	PeasExtensionBase parent_instance;
	GeditView *view;
	gulong key_press_handler_id;
	gulong buffer_changed_handler_id;
	gulong mark_set_handler_id;
	GList *active_stops;
	PlaceholderStop *current_stop;
	gboolean is_mirroring;
};
enum {
	VIEW_PROP_0,
	VIEW_PROP_VIEW
};

static void gedit_view_activatable_iface_init(GeditViewActivatableInterface *iface);
G_DEFINE_DYNAMIC_TYPE_EXTENDED(
	CSnippetViewPlugin,
	c_snippet_view_plugin,
	PEAS_TYPE_EXTENSION_BASE,
	0,
	G_IMPLEMENT_INTERFACE_DYNAMIC(GEDIT_TYPE_VIEW_ACTIVATABLE,
	gedit_view_activatable_iface_init)
)

static void free_placeholder_stop(GtkTextBuffer *buffer, PlaceholderStop *stop) {
	if (stop == NULL) {
		return;
	}
	if (stop->start != NULL && !gtk_text_mark_get_deleted(stop->start)) {
		gtk_text_buffer_delete_mark(buffer, stop->start);
	}
	if (stop->end != NULL && !gtk_text_mark_get_deleted(stop->end)) {
		gtk_text_buffer_delete_mark(buffer, stop->end);
	}
	for (GList *m = stop->mirrors; m != NULL; m = m->next) {
		MirrorSpan *ms = (MirrorSpan *)m->data;
		if (ms->start != NULL && !gtk_text_mark_get_deleted(ms->start)) {
			gtk_text_buffer_delete_mark(buffer, ms->start);
		}
		if (ms->end != NULL && !gtk_text_mark_get_deleted(ms->end)) {
			gtk_text_buffer_delete_mark(buffer, ms->end);
		}
		g_free(ms);
	}
	g_list_free(stop->mirrors);
	g_free(stop);
}

static void clear_placeholder_stops(CSnippetViewPlugin *plugin) {
	GtkTextBuffer *buffer = (plugin->view != NULL)
	? gtk_text_view_get_buffer(GTK_TEXT_VIEW(plugin->view)) : NULL;
	if (plugin->current_stop != NULL) {
		if (buffer != NULL) {
			free_placeholder_stop(buffer, plugin->current_stop);
		}
		plugin->current_stop = NULL;
	}
	if (plugin->active_stops != NULL) {
		for (GList *l = plugin->active_stops; l != NULL; l = l->next) {
			if (buffer != NULL) {
				free_placeholder_stop(buffer, (PlaceholderStop *)l->data);
			}
		}
		g_list_free(plugin->active_stops);
		plugin->active_stops = NULL;
	}
}

static gint compare_placeholder_stops(gconstpointer a, gconstpointer b) {
	const PlaceholderStop *pa = (const PlaceholderStop *)a;
	const PlaceholderStop *pb = (const PlaceholderStop *)b;
	if (pa->index == pb->index) return 0;
	if (pa->index == 0) return 1;
	if (pb->index == 0) return -1;
	return (pa->index < pb->index) ? -1 : 1;
}

static void on_buffer_changed_mirror(GtkTextBuffer *buffer, gpointer user_data) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(user_data);
	if (plugin->is_mirroring || plugin->current_stop == NULL || plugin->current_stop->mirrors == NULL) {
		return;
	}
	PlaceholderStop *cur = plugin->current_stop;
	if (gtk_text_mark_get_deleted(cur->start) || gtk_text_mark_get_deleted(cur->end)) {
		return;
	}
	GtkTextIter p_start, p_end;
	gtk_text_buffer_get_iter_at_mark(buffer, &p_start, cur->start);
	gtk_text_buffer_get_iter_at_mark(buffer, &p_end, cur->end);
	gchar *primary_text = gtk_text_buffer_get_text(buffer, &p_start, &p_end, FALSE);
	plugin->is_mirroring = TRUE;
	for (GList *m = cur->mirrors; m != NULL; m = m->next) {
		MirrorSpan *ms = (MirrorSpan *)m->data;
		if (gtk_text_mark_get_deleted(ms->start) || gtk_text_mark_get_deleted(ms->end)) {
			continue;
		}
		GtkTextIter m_start, m_end;
		gtk_text_buffer_get_iter_at_mark(buffer, &m_start, ms->start);
		gtk_text_buffer_get_iter_at_mark(buffer, &m_end, ms->end);
		gchar *existing = gtk_text_buffer_get_text(buffer, &m_start, &m_end, FALSE);
		if (g_strcmp0(existing, primary_text) != 0) {
			gtk_text_buffer_delete(buffer, &m_start, &m_end);
			gtk_text_buffer_get_iter_at_mark(buffer, &m_start, ms->start);
			gtk_text_buffer_insert(buffer, &m_start, primary_text, -1);
		}
		g_free(existing);
	}
	plugin->is_mirroring = FALSE;
	g_free(primary_text);
}

static void on_buffer_mark_set(GtkTextBuffer *buffer, GtkTextIter *location, GtkTextMark *mark, gpointer user_data) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(user_data);
	if (plugin->is_mirroring || plugin->current_stop == NULL) {
		return;
	}
	if (mark != gtk_text_buffer_get_insert(buffer)) {
		return;
	}
	PlaceholderStop *cur = plugin->current_stop;
	if (gtk_text_mark_get_deleted(cur->start) || gtk_text_mark_get_deleted(cur->end)) {
		clear_placeholder_stops(plugin);
		return;
	}
	GtkTextIter s_iter, e_iter;
	gtk_text_buffer_get_iter_at_mark(buffer, &s_iter, cur->start);
	gtk_text_buffer_get_iter_at_mark(buffer, &e_iter, cur->end);
	if (gtk_text_iter_compare(location, &s_iter) < 0 ||
	gtk_text_iter_compare(location, &e_iter) > 0) {
		clear_placeholder_stops(plugin);
	}
}

static gboolean jump_to_next_placeholder(CSnippetViewPlugin *plugin) {
	GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(plugin->view));
	if (plugin->current_stop != NULL) {
		free_placeholder_stop(buffer, plugin->current_stop);
		plugin->current_stop = NULL;
	}
	if (plugin->active_stops == NULL) {
		return FALSE;
	}
	PlaceholderStop *next_stop = (PlaceholderStop *)plugin->active_stops->data;
	plugin->active_stops = g_list_remove(plugin->active_stops, next_stop);
	plugin->is_mirroring = TRUE;
	if (!gtk_text_mark_get_deleted(next_stop->start) && !gtk_text_mark_get_deleted(next_stop->end)) {
		GtkTextIter start_iter, end_iter;
		gtk_text_buffer_get_iter_at_mark(buffer, &start_iter, next_stop->start);
		gtk_text_buffer_get_iter_at_mark(buffer, &end_iter, next_stop->end);
		gtk_text_buffer_select_range(buffer, &start_iter, &end_iter);
		gtk_text_view_scroll_mark_onscreen(GTK_TEXT_VIEW(plugin->view), next_stop->start);
	}
	plugin->is_mirroring = FALSE;
	if (next_stop->index == 0 || plugin->active_stops == NULL) {
		free_placeholder_stop(buffer, next_stop);
		clear_placeholder_stops(plugin);
	} else {
		plugin->current_stop = next_stop;
	}
	return TRUE;
}

static gchar *apply_line_indent(const gchar *content, const gchar *indent) {
	if (indent == NULL || indent[0] == '\0') {
		return g_strdup(content);
	}
	GString *result = g_string_new("");
	const gchar *p = content;
	while (*p != '\0') {
		g_string_append_c(result, *p);
		if (*p == '\n' && *(p + 1) != '\0') {
			g_string_append(result, indent);
		}
		p++;
	}
	return g_string_free(result, FALSE);
}

static gchar *to_upper_identifier(const gchar *str) {
	gchar *upper = g_ascii_strup(str, -1);
	for (gchar *p = upper; *p != '\0'; p++) {
		if (!g_ascii_isalnum(*p)) {
			*p = '_';
		}
	}
	return upper;
}

/* 動的変数を展開する（要 g_free） */
static gchar *expand_dynamic_variables(GtkTextBuffer *buffer, const gchar *raw_snippet) {
	if (raw_snippet == NULL) {
		return g_strdup("");
	}
	GDateTime *now = g_date_time_new_now_local();
	gchar *date_str = g_date_time_format(now, "%Y-%m-%d");
	gchar *datetime_str = g_date_time_format(now, "%Y-%m-%d %H:%M:%S");
	gchar *year_str = g_date_time_format(now, "%Y");
	g_date_time_unref(now);
	gchar *filename_str = NULL;
	gchar *basename_str = NULL;
	if (GEDIT_IS_DOCUMENT(buffer)) {
		GtkSourceFile *sfile = gedit_document_get_file(GEDIT_DOCUMENT(buffer));
		GFile *location = (sfile != NULL) ? gtk_source_file_get_location(sfile) : NULL;
		if (location != NULL) {
			filename_str = g_file_get_basename(location);
		}
	}
	if (filename_str == NULL) {
		filename_str = g_strdup("Untitled");
	}
	const gchar *dot = strrchr(filename_str, '.');
	if (dot != NULL && dot != filename_str) {
		basename_str = g_strndup(filename_str, (gsize)(dot - filename_str));
	} else {
		basename_str = g_strdup(filename_str);
	}
	gchar *filename_upper_str = g_ascii_strup(filename_str, -1);
	gchar *basename_upper_str = to_upper_identifier(basename_str);
	const gchar *real_name = g_get_real_name();
	const gchar *author_str = (real_name != NULL && real_name[0] != '\0' && g_strcmp0(real_name, "Unknown") != 0)
	? real_name : g_get_user_name();
	GtkClipboard *clipboard = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
	gchar *clipboard_str = (clipboard != NULL) ? gtk_clipboard_wait_for_text(clipboard) : NULL;
	if (clipboard_str == NULL) {
		clipboard_str = g_strdup("");
	}
	GRegex *regex = g_regex_new("\\$(?:\\{([A-Z0-9_]+)\\}|([A-Z0-9_]+))", 0, 0, NULL);
	GMatchInfo *match_info = NULL;
	GString *result = g_string_new("");
	gsize last_pos = 0;
	gsize raw_len = strlen(raw_snippet);
	if (g_regex_match(regex, raw_snippet, 0, &match_info)) {
		while (g_match_info_matches(match_info)) {
			gint match_start = 0, match_end = 0;
			g_match_info_fetch_pos(match_info, 0, &match_start, &match_end);
			if ((gsize)match_start > last_pos) {
				g_string_append_len(result, raw_snippet + last_pos, (gsize)match_start - last_pos);
			}
			gchar *brace_var = g_match_info_fetch(match_info, 1);
			gchar *plain_var = g_match_info_fetch(match_info, 2);
			const gchar *var_name = (brace_var != NULL && brace_var[0] != '\0') ? brace_var : plain_var;
			if (g_strcmp0(var_name, "DATE") == 0) {
				g_string_append(result, date_str);
			} else if (g_strcmp0(var_name, "DATETIME") == 0) {
				g_string_append(result, datetime_str);
			} else if (g_strcmp0(var_name, "YEAR") == 0) {
				g_string_append(result, year_str);
			} else if (g_strcmp0(var_name, "FILENAME") == 0) {
				g_string_append(result, filename_str);
			} else if (g_strcmp0(var_name, "FILENAME_UPPER") == 0) {
				g_string_append(result, filename_upper_str);
			} else if (g_strcmp0(var_name, "BASENAME") == 0) {
				g_string_append(result, basename_str);
			} else if (g_strcmp0(var_name, "BASENAME_UPPER") == 0) {
				g_string_append(result, basename_upper_str);
			} else if (g_strcmp0(var_name, "AUTHOR") == 0) {
				g_string_append(result, author_str);
			} else if (g_strcmp0(var_name, "CLIPBOARD") == 0) {
				g_string_append(result, clipboard_str);
			} else if (g_strcmp0(var_name, "UUID") == 0) {
				gchar *uuid = g_uuid_string_random();
				g_string_append(result, uuid);
				g_free(uuid);
			} else {
				g_string_append_len(result, raw_snippet + match_start, (gsize)(match_end - match_start));
			}
			g_free(brace_var);
			g_free(plain_var);
			last_pos = (gsize)match_end;
			g_match_info_next(match_info, NULL);
		}
	}
	if (last_pos < raw_len) {
		g_string_append_len(result, raw_snippet + last_pos, raw_len - last_pos);
	}
	g_match_info_free(match_info);
	g_regex_unref(regex);
	g_free(date_str);
	g_free(datetime_str);
	g_free(year_str);
	g_free(filename_str);
	g_free(filename_upper_str);
	g_free(basename_str);
	g_free(basename_upper_str);
	g_free(clipboard_str);
	return g_string_free(result, FALSE);
}

/* プレースホルダーと同一番号ミラーを解析して展開する */
static void insert_snippet_with_placeholders(CSnippetViewPlugin *plugin,
GtkTextBuffer *buffer,
GtkTextIter *insert_iter,
const gchar *raw_snippet) {
	clear_placeholder_stops(plugin);
	GRegex *regex = g_regex_new("\\$(?:\\{([0-9]+)(?::([^}]*))?\\}|([0-9]+))", 0, 0, NULL);
	GMatchInfo *match_info = NULL;
	GString *clean_text = g_string_new("");
	typedef struct {
		gint index;
		gsize start_byte;
		gsize end_byte;
	} TempSpan;
	GArray *spans = g_array_new(FALSE, FALSE, sizeof(TempSpan));
	GHashTable *first_defaults = g_hash_table_new_full(g_direct_hash, g_direct_equal, NULL, g_free);
	gsize last_pos = 0;
	gsize raw_len = strlen(raw_snippet);
	if (g_regex_match(regex, raw_snippet, 0, &match_info)) {
		while (g_match_info_matches(match_info)) {
			gint match_start = 0, match_end = 0;
			g_match_info_fetch_pos(match_info, 0, &match_start, &match_end);
			if ((gsize)match_start > last_pos) {
				g_string_append_len(clean_text, raw_snippet + last_pos, (gsize)match_start - last_pos);
			}
			gchar *brace_num = g_match_info_fetch(match_info, 1);
			gchar *default_val = g_match_info_fetch(match_info, 2);
			gchar *plain_num = g_match_info_fetch(match_info, 3);
			const gchar *num_str = (brace_num != NULL && brace_num[0] != '\0') ? brace_num : plain_num;
			gint idx = (num_str != NULL) ? (gint)g_ascii_strtoll(num_str, NULL, 10) : 0;
			const gchar *resolved_default = NULL;
			if (default_val != NULL && default_val[0] != '\0') {
				resolved_default = default_val;
			if (!g_hash_table_contains(first_defaults, GINT_TO_POINTER(idx))) {
				g_hash_table_insert(first_defaults, GINT_TO_POINTER(idx), g_strdup(default_val));
			}
			} else {
				resolved_default = (const gchar *)g_hash_table_lookup(first_defaults, GINT_TO_POINTER(idx));
			}
			TempSpan span;
			span.index = idx;
			span.start_byte = clean_text->len;
			if (resolved_default != NULL && resolved_default[0] != '\0') {
				g_string_append(clean_text, resolved_default);
			}
			span.end_byte = clean_text->len;
			g_array_append_val(spans, span);
			g_free(brace_num);
			g_free(default_val);
			g_free(plain_num);
			last_pos = (gsize)match_end;
			g_match_info_next(match_info, NULL);
		}
	}
	if (last_pos < raw_len) {
		g_string_append_len(clean_text, raw_snippet + last_pos, raw_len - last_pos);
	}
	g_hash_table_destroy(first_defaults);
	g_match_info_free(match_info);
	g_regex_unref(regex);
	plugin->is_mirroring = TRUE;
	gint base_char_offset = gtk_text_iter_get_offset(insert_iter);
	gtk_text_buffer_insert(buffer, insert_iter, clean_text->str, -1);
	plugin->is_mirroring = FALSE;
	GHashTable *stop_by_index = g_hash_table_new(g_direct_hash, g_direct_equal);
	for (guint i = 0; i < spans->len; i++) {
		TempSpan span = g_array_index(spans, TempSpan, i);
		glong start_chars = g_utf8_strlen(clean_text->str, (gssize)span.start_byte);
		glong end_chars = g_utf8_strlen(clean_text->str, (gssize)span.end_byte);
		GtkTextIter s_iter, e_iter;
		gtk_text_buffer_get_iter_at_offset(buffer, &s_iter, base_char_offset + (gint)start_chars);
		gtk_text_buffer_get_iter_at_offset(buffer, &e_iter, base_char_offset + (gint)end_chars);
		GtkTextMark *m_start = gtk_text_buffer_create_mark(buffer, NULL, &s_iter, TRUE);
		GtkTextMark *m_end = gtk_text_buffer_create_mark(buffer, NULL, &e_iter, FALSE);
		PlaceholderStop *existing = (span.index > 0)
		? (PlaceholderStop *)g_hash_table_lookup(stop_by_index, GINT_TO_POINTER(span.index))
		: NULL;
		if (existing == NULL) {
			PlaceholderStop *stop = g_new0(PlaceholderStop, 1);
			stop->index = span.index;
			stop->start = m_start;
			stop->end = m_end;
			stop->mirrors = NULL;
			plugin->active_stops = g_list_append(plugin->active_stops, stop);
			if (span.index > 0) {
				g_hash_table_insert(stop_by_index, GINT_TO_POINTER(span.index), stop);
			}
		} else {
			MirrorSpan *ms = g_new0(MirrorSpan, 1);
			ms->start = m_start;
			ms->end = m_end;
			existing->mirrors = g_list_append(existing->mirrors, ms);
		}
	}
	g_hash_table_destroy(stop_by_index);
	g_array_free(spans, TRUE);
	g_string_free(clean_text, TRUE);
	if (plugin->active_stops != NULL) {
		plugin->active_stops = g_list_sort(plugin->active_stops, compare_placeholder_stops);
		jump_to_next_placeholder(plugin);
	}
}

/* スニペット本体を指定範囲（削除対象範囲）へ展開挿入する共通関数 */
static void execute_snippet_expansion(CSnippetViewPlugin *plugin,
						GtkTextBuffer *buffer,
						GtkTextIter *replace_start,
						GtkTextIter *replace_end,
						const gchar *raw_snippet) {
	gchar *expanded = expand_dynamic_variables(buffer, raw_snippet);
	GtkTextIter line_start = *replace_start;
	gtk_text_iter_set_line_offset(&line_start, 0);
	GtkTextIter indent_end = line_start;
	while (!gtk_text_iter_ends_line(&indent_end)) {
		gunichar ch = gtk_text_iter_get_char(&indent_end);
		if (ch != ' ' && ch != '\t') {
			break;
		}
		gtk_text_iter_forward_char(&indent_end);
	}
	gchar *indent = gtk_text_buffer_get_text(buffer, &line_start, &indent_end, FALSE);
	gchar *indented = apply_line_indent(expanded, indent);
	g_free(expanded);
	gtk_text_buffer_begin_user_action(buffer);
	if (!gtk_text_iter_equal(replace_start, replace_end)) {
		plugin->is_mirroring = TRUE;
		gtk_text_buffer_delete(buffer, replace_start, replace_end);
		plugin->is_mirroring = FALSE;
	}
	insert_snippet_with_placeholders(plugin, buffer, replace_start, indented);
	gtk_text_buffer_end_user_action(buffer);
	g_free(indented);
	g_free(indent);
}

static gboolean on_view_key_press_event(GtkWidget *widget, GdkEventKey *event, gpointer user_data) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(user_data);
	GdkModifierType modifiers = gtk_accelerator_get_default_mod_mask();
	GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(plugin->view));
	/* 1. Escキーでアクティブなプレースホルダー・ミラーモードを終了 */
	if ((event->state & modifiers) == 0 && event->keyval == GDK_KEY_Escape) {
		if (plugin->current_stop != NULL || plugin->active_stops != NULL) {
			clear_placeholder_stops(plugin);
			return TRUE;
		}
		return FALSE;
	}
	/* 2. ショートカットキーによる直接展開の判定 */
	if (!event->is_modifier && event->keyval != GDK_KEY_Tab && event->keyval != GDK_KEY_Escape) {
		const gchar *lang_id = NULL;
		if (GTK_SOURCE_IS_BUFFER(buffer)) {
			GtkSourceLanguage *lang = gtk_source_buffer_get_language(GTK_SOURCE_BUFFER(buffer));
			if (lang != NULL) {
				lang_id = gtk_source_language_get_id(lang);
			}
		}
		gchar *sc_snippet = lookup_snippet_by_shortcut(event->keyval, event->state, lang_id);
		if (sc_snippet != NULL) {
			GtkTextIter sel_start, sel_end;
			if (!gtk_text_buffer_get_selection_bounds(buffer, &sel_start, &sel_end)) {
				gtk_text_buffer_get_iter_at_mark(buffer, &sel_start, gtk_text_buffer_get_insert(buffer));
				sel_end = sel_start;
			}
			execute_snippet_expansion(plugin, buffer, &sel_start, &sel_end, sc_snippet);
			g_free(sc_snippet);
			return TRUE;
		}
	}
	/* 3. Tabキー以外の通常キーはエディタへ委譲 */
	if ((event->state & modifiers) != 0 || event->keyval != GDK_KEY_Tab) {
		return FALSE;
	}
	/* 4. すでにスニペット展開中で次のプレースホルダーが残っている場合はジャンプ */
	if (plugin->active_stops != NULL) {
		return jump_to_next_placeholder(plugin);
	}
	/* 最後のプレースホルダー編集中ならモード終了して通常のTabへ */
	if (plugin->current_stop != NULL) {
		clear_placeholder_stops(plugin);
		return FALSE;
	}
	/* 5. カーソル直前の単語（Trigger）を検出して展開 */
	if (gtk_text_buffer_get_has_selection(buffer)) {
		return FALSE;
	}
	GtkTextIter cursor_iter;
	gtk_text_buffer_get_iter_at_mark(buffer, &cursor_iter, gtk_text_buffer_get_insert(buffer));
	GtkTextIter word_start = cursor_iter;
	while (!gtk_text_iter_starts_line(&word_start)) {
		GtkTextIter prev = word_start;
		gtk_text_iter_backward_char(&prev);
		gunichar ch = gtk_text_iter_get_char(&prev);
		if (g_unichar_isspace(ch)) {
			break;
		}
		word_start = prev;
	}
	if (gtk_text_iter_equal(&word_start, &cursor_iter)) {
		return FALSE;
	}
	const gchar *current_lang_id = NULL;
	if (GTK_SOURCE_IS_BUFFER(buffer)) {
		GtkSourceLanguage *lang = gtk_source_buffer_get_language(GTK_SOURCE_BUFFER(buffer));
		if (lang != NULL) {
			current_lang_id = gtk_source_language_get_id(lang);
		}
	}
	gchar *trigger = gtk_text_buffer_get_text(buffer, &word_start, &cursor_iter, FALSE);
	gchar *raw_snippet = lookup_snippet_content(trigger, current_lang_id);
	g_free(trigger);
	if (raw_snippet == NULL) {
		return FALSE;
	}
	execute_snippet_expansion(plugin, buffer, &word_start, &cursor_iter, raw_snippet);
	g_free(raw_snippet);
	return TRUE;
}

static void c_snippet_view_plugin_activate(GeditViewActivatable *activatable) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(activatable);
	GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(plugin->view));
	plugin->key_press_handler_id = g_signal_connect(
	plugin->view, "key-press-event", G_CALLBACK(on_view_key_press_event), plugin);
	plugin->buffer_changed_handler_id = g_signal_connect(
	buffer, "changed", G_CALLBACK(on_buffer_changed_mirror), plugin);
	plugin->mark_set_handler_id = g_signal_connect(
	buffer, "mark-set", G_CALLBACK(on_buffer_mark_set), plugin);
}

static void c_snippet_view_plugin_deactivate(GeditViewActivatable *activatable) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(activatable);
	clear_placeholder_stops(plugin);
	if (plugin->view != NULL) {
		GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(plugin->view));
		if (plugin->key_press_handler_id > 0) {
			g_signal_handler_disconnect(plugin->view, plugin->key_press_handler_id);
			plugin->key_press_handler_id = 0;
		}
		if (buffer != NULL) {
			if (plugin->buffer_changed_handler_id > 0) {
				g_signal_handler_disconnect(buffer, plugin->buffer_changed_handler_id);
				plugin->buffer_changed_handler_id = 0;
			}
			if (plugin->mark_set_handler_id > 0) {
				g_signal_handler_disconnect(buffer, plugin->mark_set_handler_id);
				plugin->mark_set_handler_id = 0;
			}
		}
	}
}

static void gedit_view_activatable_iface_init(GeditViewActivatableInterface *iface) {
	iface->activate = c_snippet_view_plugin_activate;
	iface->deactivate = c_snippet_view_plugin_deactivate;
}

static void c_snippet_view_plugin_set_property(GObject *object, guint prop_id, const GValue *value, GParamSpec *pspec) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(object);
	switch (prop_id) {
		case VIEW_PROP_VIEW:
		plugin->view = GEDIT_VIEW(g_value_dup_object(value));
		break;
		default:
		G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
		break;
	}
}

static void c_snippet_view_plugin_get_property(GObject *object, guint prop_id, GValue *value, GParamSpec *pspec) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(object);
	switch (prop_id) {
		case VIEW_PROP_VIEW:
			g_value_set_object(value, plugin->view);
			break;
		default:
			G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
			break;
	}
}

static void c_snippet_view_plugin_dispose(GObject *object) {
	CSnippetViewPlugin *plugin = C_SNIPPET_VIEW_PLUGIN(object);
	clear_placeholder_stops(plugin);
	g_clear_object(&plugin->view);
	G_OBJECT_CLASS(c_snippet_view_plugin_parent_class)->dispose(object);
}

static void c_snippet_view_plugin_init(CSnippetViewPlugin *plugin) {
	plugin->view = NULL;
	plugin->key_press_handler_id = 0;
	plugin->buffer_changed_handler_id = 0;
	plugin->mark_set_handler_id = 0;
	plugin->active_stops = NULL;
	plugin->current_stop = NULL;
	plugin->is_mirroring = FALSE;
}

static void c_snippet_view_plugin_class_init(CSnippetViewPluginClass *klass) {
	GObjectClass *object_class = G_OBJECT_CLASS(klass);
	object_class->set_property = c_snippet_view_plugin_set_property;
	object_class->get_property = c_snippet_view_plugin_get_property;
	object_class->dispose = c_snippet_view_plugin_dispose;
	g_object_class_override_property(object_class, VIEW_PROP_VIEW, "view");
}

static void c_snippet_view_plugin_class_finalize(CSnippetViewPluginClass *klass) {
}

/* =========================================================================
 •	4. libpeas への登録
 • ========================================================================= */
G_MODULE_EXPORT void peas_register_types(PeasObjectModule *module) {
	c_snippet_app_plugin_register_type(G_TYPE_MODULE(module));
	c_snippet_window_plugin_register_type(G_TYPE_MODULE(module));
	c_snippet_view_plugin_register_type(G_TYPE_MODULE(module));
	peas_object_module_register_extension_type(
				module,
				GEDIT_TYPE_APP_ACTIVATABLE,
				C_TYPE_SNIPPET_APP_PLUGIN
			);
	peas_object_module_register_extension_type(
				module,
				GEDIT_TYPE_WINDOW_ACTIVATABLE,
				C_TYPE_SNIPPET_WINDOW_PLUGIN
			);
	peas_object_module_register_extension_type(
				module,
				GEDIT_TYPE_VIEW_ACTIVATABLE,
				C_TYPE_SNIPPET_VIEW_PLUGIN
			);
}
