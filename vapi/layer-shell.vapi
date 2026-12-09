namespace Sit {
	[CCode (cheader_filename = "sit/sit.h", lower_case_cprefix = "sit_layer_")]
	namespace LayerShell {
		[CCode (cname = "SitLayerShellEdge", cprefix = "SIT_LAYER_SHELL_EDGE_", type_id = "sit_layer_shell_edge_get_type ()")]
		public enum Edge {
			LEFT,
			RIGHT,
			TOP,
			BOTTOM
		}
		[CCode (cname = "SitLayerShellKeyboardMode", cprefix = "SIT_LAYER_SHELL_KEYBOARD_MODE_", type_id = "sit_layer_shell_keyboard_mode_get_type ()")]
		public enum KeyboardMode {
			NONE,
			EXCLUSIVE,
			ON_DEMAND
		}
		[CCode (cname = "SitLayerShellLayer", cprefix = "SIT_LAYER_SHELL_LAYER_", type_id = "sit_layer_shell_layer_get_type ()")]
		public enum Layer {
			BACKGROUND,
			BOTTOM,
			TOP,
			OVERLAY
		}
		public static bool is_supported ();
		public static uint get_protocol_version ();
		public static void init_for_window (Sit.Window window);
		public static bool is_layer_window (Sit.Window window);
		public static void set_namespace (Sit.Window window, string? name_space);
		public static unowned string get_namespace (Sit.Window window);
		public static void set_layer (Sit.Window window, Sit.LayerShell.Layer layer);
		public static Sit.LayerShell.Layer get_layer (Sit.Window window);
		public static void set_monitor (Sit.Window window, Sit.Monitor? monitor);
		public static unowned Sit.Monitor? get_monitor (Sit.Window window);
		public static void set_anchor (Sit.Window window, Sit.LayerShell.Edge edge, bool anchor_to_edge);
		public static bool get_anchor (Sit.Window window, Sit.LayerShell.Edge edge);
		public static void set_margin (Sit.Window window, Sit.LayerShell.Edge edge, int margin_size);
		public static int get_margin (Sit.Window window, Sit.LayerShell.Edge edge);
		public static void set_exclusive_zone (Sit.Window window, int exclusive_zone);
		public static int get_exclusive_zone (Sit.Window window);
		public static void auto_exclusive_zone_enable (Sit.Window window);
		public static bool auto_exclusive_zone_is_enabled (Sit.Window window);
		public static void set_keyboard_mode (Sit.Window window, Sit.LayerShell.KeyboardMode mode);
		public static Sit.LayerShell.KeyboardMode get_keyboard_mode (Sit.Window window);
		public static void set_respect_close (Sit.Window window, bool respect_close);
		public static bool get_respect_close (Sit.Window window);
	}
}
