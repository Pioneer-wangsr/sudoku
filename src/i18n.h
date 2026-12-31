#pragma once

#include <cstdint>
#include <map>
#include <string>

enum class Language : uint32_t {
  ENGLISH,
  CHINESE,
  MAX,
};

class I18n {
 public:
  enum class Key {
    ASK_KEY_MAP,
    INPUT_ERROR,
    LOAD_PROGRESS_FAIL,
    ASK_QUIT,
    ASK_SAVE,
    ASK_SAVE_PATH,
    FILE_EXIST_ERROR,
    CONTINUE,
    UNDO_ERROR,
    REDO_ERROR,
    CONGRATULATION,
    NOT_COMPLETED,
    ASK_DIFFICULTY,
    CANDIDATE_HINT,
    CANDIDATE_ON,
    CANDIDATE_OFF,
    CANDIDATE_TOGGLE_TIP,
    CANDIDATE_LABEL,
    CANDIDATE_NONE,
    CANDIDATE_EMPTY,
    MODE_LABEL,
    MODE_NORMAL,
    MODE_NOTE,
    MODE_TOGGLE_TIP,
    NOTE_LABEL,
    NOTE_EMPTY,
    NOTE_NONE,
    ASK_SAVE_MODE,
    SAVE_SUCCESS,
    SAVE_FAIL,
  };
  using Dict = std::map<Key, std::string>;

  static I18n& Instance();
  void SetLanguage(Language);
  std::string Get(Key) const;

 private:
  I18n();

  Dict* dict_;
};
