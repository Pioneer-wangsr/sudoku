#include "i18n.h"

#include <cassert>

I18n::Dict english = {
    {I18n::Key::ASK_KEY_MAP, "Keymap mode: 1 WASD 2 VIM"},
    {I18n::Key::INPUT_ERROR, "Input error!"},
    {I18n::Key::LOAD_PROGRESS_FAIL, "Load progress failed!"},
    {I18n::Key::ASK_QUIT, "Quit game? [Y/N]"},
    {I18n::Key::ASK_SAVE, "Do you want to save the game progress? [Y/N]"},
    {I18n::Key::ASK_SAVE_PATH, "Input path of the progress file:"},
    {I18n::Key::FILE_EXIST_ERROR, "This file is already exist."},
    {I18n::Key::CONTINUE, "Continue."},
    {I18n::Key::UNDO_ERROR, "No more action to undo."},
    {I18n::Key::REDO_ERROR, "No more action to redo."},
    {I18n::Key::CONGRATULATION, "Congratulation! You Win!"},
    {I18n::Key::NOT_COMPLETED, "Sorry, not completed."},
    {I18n::Key::ASK_DIFFICULTY, "Select difficulty: 1 Easy 2 Normal 3 Hard"},
    {I18n::Key::CANDIDATE_HINT, "Candidate hints"},
    {I18n::Key::CANDIDATE_ON, "ON"},
    {I18n::Key::CANDIDATE_OFF, "OFF"},
    {I18n::Key::CANDIDATE_TOGGLE_TIP, "press c to toggle"},
    {I18n::Key::CANDIDATE_LABEL, "Candidates"},
    {I18n::Key::CANDIDATE_NONE, "current cell is fixed or filled, no candidates"},
    {I18n::Key::CANDIDATE_EMPTY, "None"},
    {I18n::Key::MODE_LABEL, "Mode"},
    {I18n::Key::MODE_NORMAL, "Normal fill"},
    {I18n::Key::MODE_NOTE, "Note"},
    {I18n::Key::MODE_TOGGLE_TIP, "press n to toggle"},
    {I18n::Key::NOTE_LABEL, "Notes"},
    {I18n::Key::NOTE_EMPTY, "None"},
    {I18n::Key::NOTE_NONE, "current cell is fixed or filled, no notes"},
    {I18n::Key::ASK_SAVE_MODE, "Loaded from a save file. 1 Overwrite original  2 Save as new file"},
    {I18n::Key::SAVE_SUCCESS, "Game saved."},
    {I18n::Key::SAVE_FAIL, "Failed to save the game."},
};
I18n::Dict chinese = {
    {I18n::Key::ASK_KEY_MAP, "设置按键模式: 1 WASD 2 VIM"},
    {I18n::Key::INPUT_ERROR, "输入错误!"},
    {I18n::Key::LOAD_PROGRESS_FAIL, "加载存档失败!"},
    {I18n::Key::ASK_QUIT, "退出游戏? [Y/N]"},
    {I18n::Key::ASK_SAVE, "保存进度? [Y/N]"},
    {I18n::Key::ASK_SAVE_PATH, "输入存档文件路径:"},
    {I18n::Key::FILE_EXIST_ERROR, "文件已存在"},
    {I18n::Key::CONTINUE, "继续"},
    {I18n::Key::UNDO_ERROR, "没有可以撤销的动作"},
    {I18n::Key::REDO_ERROR, "没有可以重做的动作"},
    {I18n::Key::CONGRATULATION, "恭喜! 你解开了谜题!"},
    {I18n::Key::NOT_COMPLETED, "对不起, 还未完成"},
    {I18n::Key::ASK_DIFFICULTY, "设置难度: 1简单 2普通 3困难"},
    {I18n::Key::CANDIDATE_HINT, "候选数字提示"},
    {I18n::Key::CANDIDATE_ON, "开"},
    {I18n::Key::CANDIDATE_OFF, "关"},
    {I18n::Key::CANDIDATE_TOGGLE_TIP, "按 c 切换"},
    {I18n::Key::CANDIDATE_LABEL, "候选数字"},
    {I18n::Key::CANDIDATE_NONE, "当前格不可填，无候选数字"},
    {I18n::Key::CANDIDATE_EMPTY, "无"},
    {I18n::Key::MODE_LABEL, "模式"},
    {I18n::Key::MODE_NORMAL, "普通填写"},
    {I18n::Key::MODE_NOTE, "笔记"},
    {I18n::Key::MODE_TOGGLE_TIP, "按 n 切换"},
    {I18n::Key::NOTE_LABEL, "笔记"},
    {I18n::Key::NOTE_EMPTY, "无"},
    {I18n::Key::NOTE_NONE, "当前格不可填写，无笔记"},
    {I18n::Key::ASK_SAVE_MODE, "当前为读档局，请选择: 1 覆盖原存档 2 另存为新文件"},
    {I18n::Key::SAVE_SUCCESS, "存档已保存"},
    {I18n::Key::SAVE_FAIL, "存档保存失败"},
};

// Default English
I18n::I18n() : dict_(&english) {}

I18n& I18n::Instance() {
  static I18n i18n;
  return i18n;
}

void I18n::SetLanguage(Language language) {
  switch (language) {
    case Language::ENGLISH:
      dict_ = &english;
      break;
    case Language::CHINESE:
      dict_ = &chinese;
      break;
    case Language::MAX:
    default:
      assert(false);
  }
}

std::string I18n::Get(Key key) const {
  assert(dict_->count(key));
  return (*dict_)[key];
}
