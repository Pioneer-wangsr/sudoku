#ifndef _SUDOKU_COMMAND_H_
#define _SUDOKU_COMMAND_H_

#include <cstdint>
#include <memory>
#include "common.h"

class CScene;

// 编辑命令类型：正式数字编辑 / 笔记切换 / 笔记清空
enum class CommandType
{
    NUMBER,
    NOTE_TOGGLE,
    NOTE_CLEAR
};

class CCommand
{
public:
    CCommand(CScene* pOwner);
    CCommand(CScene *pOwner, CommandType type);
    CCommand(CScene *pOwner, const point_t &point, int preValue, int curValue,
             uint16_t preNotes = 0, uint16_t curNotes = 0,
             CommandType type = CommandType::NUMBER);
    CCommand(const CCommand &);
    ~CCommand();

    bool execute(int nInputValue);
    void undo();
    void redo();
    point_t getPoint() { return _stPoint; }
    int getPreValue() { return _nPreValue; }
    int getCurValue() { return _nCurValue; }
    uint16_t getPreNotes() { return _preNotes; }
    uint16_t getCurNotes() { return _curNotes; }
    CommandType getType() { return _type; }
    void setPoint(const point_t &point) { _stPoint = point; }
    void setPreValue(int preValue) { _nPreValue = preValue; }
    void setCurValue(int curValue) { _nCurValue = curValue; }
    void setPreNotes(uint16_t preNotes) { _preNotes = preNotes; }
    void setType(CommandType type) { _type = type; }

private:
    CScene* _pOwner;
    point_t _stPoint{0, 0};
    int _nPreValue{0};
    int _nCurValue{0};
    uint16_t _preNotes{0};               // 编辑前的笔记位掩码快照
    uint16_t _curNotes{0};               // 编辑完成后的笔记位掩码快照
    CommandType _type{CommandType::NUMBER};
};

#endif