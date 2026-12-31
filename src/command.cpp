#include "scene.h"
#include "command.h"

CCommand::CCommand(CScene *pOwner) : _pOwner(pOwner)
{}

CCommand::CCommand(CScene *pOwner, CommandType type) : _pOwner(pOwner), _type(type)
{}

CCommand::CCommand(CScene *pOwner, const point_t &point, int preValue, int curValue,
                   uint16_t preNotes, uint16_t curNotes, CommandType type)
    : _pOwner(pOwner), _stPoint(point), _nPreValue(preValue), _nCurValue(curValue),
      _preNotes(preNotes), _curNotes(curNotes), _type(type) {}

CCommand::CCommand(const CCommand &rhs)
: _pOwner(rhs._pOwner)
, _stPoint(rhs._stPoint)
, _nPreValue(rhs._nPreValue)
, _nCurValue(rhs._nCurValue)
, _preNotes(rhs._preNotes)
, _curNotes(rhs._curNotes)
, _type(rhs._type)
{}

CCommand::~CCommand(){}

bool CCommand::execute(int nInputValue)
{
    if (!_pOwner)
        return false;

    // 记录本次编辑发生的位置，撤销时光标回到这里
    _stPoint = _pOwner->getCurPoint();

    bool changed = false;
    switch (_type)
    {
    case CommandType::NUMBER:
        // 写入前判断是否真实改变：固定格、空格按 0、写入相同数字均失败
        changed = _pOwner->applyNumberEdit(_stPoint, nInputValue, _nPreValue, _preNotes);
        if (changed)
        {
            _nCurValue = nInputValue;
        }
        break;

    case CommandType::NOTE_TOGGLE:
        // 仅可编辑空格生效，切换必然改变笔记
        changed = _pOwner->applyNoteToggle(_stPoint, nInputValue, _preNotes);
        break;

    case CommandType::NOTE_CLEAR:
        // 仅可编辑空格且有笔记时生效
        changed = _pOwner->applyNoteClear(_stPoint, _preNotes);
        break;

    default:
        changed = false;
        break;
    }

    // 记录编辑完成后的笔记掩码，供 redo 一步恢复
    if (changed)
        _curNotes = _pOwner->getNoteMask(_stPoint);

    return changed;
}

void CCommand::undo()
{
    if (_pOwner)
    {
        // 同时恢复正式数字与笔记，并把光标移回编辑发生的位置
        _pOwner->restoreCell(_stPoint, _nPreValue, _preNotes);
    }

    return;
}
void CCommand::redo()
{
    if (_pOwner)
    {
        // 一步恢复光标位置、正式数字与笔记到编辑完成后的状态
        _pOwner->restoreCell(_stPoint, _nCurValue, _curNotes);
    }

    return;
}