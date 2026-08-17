#include <unordered_map>
extern std::unordered_map<std::string, std::unordered_map<std::string, std::string>> g_descriptions;
void InitDescriptions();

#if defined(NINECRAFT)
extern "C" {
    void ninecraft_mod_on_minecraft_grab_mouse(void* minecraft, int version_id);
    void ninecraft_mod_on_minecraft_release_mouse(void* minecraft, int version_id);
    void ninecraft_mod_on_key_pressed(int key);
    void ninecraft_mod_on_key_released(int key);
    void ninecraft_mod_on_minecraft_init(void* minecraft, int version_id);
    void ninecraft_mod_on_load(void* minecraft_handle, int version_id);
}
#endif
