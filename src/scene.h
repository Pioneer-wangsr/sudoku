#ifndef _SUDOKU_SCENE_H_
#define _SUDOKU_SCENE_H_

#include <cstdint>
#include <iostream>
#include <vector>
#include "common.h"
#include "block.h"
#include "command.h"

//数独场景类
class CScene
{
  public:
    CScene(int index = 3);
    virtual ~CScene();

    void generate();
    void show() const;

    bool setCurValue(const int nCurValue, int& nLastValue);
    bool setPointValue(const point_t&, const int);
    point_t getCurPoint();

    void eraseRandomGrids(const int count);
    bool isComplete();

    void play();
    bool save(const char *filename);
    bool load(const char *filename);

    void setMode(KeyMode mode);

  private:
    void init(); // 将每个格子的指针放到block里面
    void setValue(const int);
    void setValue(const point_t &, const int);
    void printUnderline(int line_no = -1) const;
    std::vector<int> getCandidates(const point_t &p) const; // 计算某空格的全部候选数字
    bool isEditable(const point_t &p) const;                // 是否为可编辑空格（ERASED 且无正式数字）
    void handleNoteInput(int num);                          // 笔记模式下的数字按键处理
    void clearNoteAt(const point_t &p);                     // 清除某格全部笔记
    std::vector<int> getNotes(const point_t &p) const;      // 获取某格的全部笔记数字
    void printStatusBar() const;                            // 棋盘下方状态栏

private:
    KeyMap *keyMap{};
    int _max_column;
    point_t _cur_point;
    bool _show_candidates{false}; // 候选数字提示开关，默认关闭
    bool _note_mode{false};       // 笔记模式开关，默认普通填写模式
    uint16_t _notes[81] = {0};    // 每个格子的笔记位掩码，bit(n-1) 表示数字 n
    CBlock _column_block[9];
    CBlock _row_block[9];
    CBlock _xy_block[3][3];
    point_value_t _map[81];

    std::vector<CCommand> _vCommand;
};

#endif