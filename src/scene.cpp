#include "scene.h"

#include <memory.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <vector>

#include "common.h"
#include "display_symbol.h"
#include "i18n.h"
#include "utility.inl"
#include "color.h"

CScene::CScene(int index)
    : _max_column(static_cast<int>(pow(index, 2)))
    , _cur_point({0, 0})
{
    init();
}

CScene::~CScene()
{
    if(keyMap) delete keyMap;
}

void CScene::show() const
{
    cls();

    printUnderline();

    // 获取光标位置的数字值（若光标在有效位置）
    int highlighted_num = UNSELECTED;
    if (_cur_point.y >= 0 && _cur_point.y < _max_column) {
        const CBlock& cursor_block = _row_block[_cur_point.y];
        highlighted_num = cursor_block.getNumberValue(_cur_point.x);
    }

    for (int row = 0; row < _max_column; ++row)
    {
        CBlock block = _row_block[row];
        if(_cur_point.y == row) block.print(_cur_point.x, highlighted_num);
        else block.print(-1, highlighted_num);
        printUnderline(row);
    }

    printStatusBar();
}

void CScene::setMode(KeyMode mode)
{
    switch (mode)
    {
    case KeyMode::NORMAL:
        keyMap = new Normal;
        break;

    case KeyMode::VIM:
        keyMap = new Vim;
        break;
    }
}

void CScene::printUnderline(int line_no) const {
    auto is_curline = (_cur_point.y == line_no);
    for (int column = 0; column < 9; ++column) {
        if((column%3) == 0 || line_no == -1 || (line_no+1)%3 == 0) {
            std::cout << Color::Modifier(Color::BOLD, Color::BG_DEFAULT, Color::FG_RED) << CORNER << Color::Modifier();
        } else {
            std::cout <<  CORNER;
        }
        auto third_symbol = (is_curline && _cur_point.x == column) ? ARROW : LINE;
        if(line_no == -1 || (line_no+1)%3 == 0) {
            std::cout << Color::Modifier(Color::BOLD, Color::BG_DEFAULT, Color::FG_RED) << LINE << third_symbol << LINE << Color::Modifier();
        } else {
            std::cout << LINE << third_symbol << LINE;
        }
    }
    std::cout << Color::Modifier(Color::BOLD, Color::BG_DEFAULT, Color::FG_RED) << CORNER << Color::Modifier()<< std::endl;
}

void CScene::init()
{
    memset(_map, UNSELECTED, sizeof(_map));
    memset(_notes, 0, sizeof(_notes)); // 场景初始化时清空全部笔记，保证干净状态
    _vRedoCommand.clear();             // 场景初始化时清空重做栈
    _loaded_filename.clear();          // 新局不关联任何读档文件

    int col = 0;
    int row = 0;

    for(col = 0; col < _max_column; ++col)
    {
        CBlock column_block;

        for(row = 0; row < _max_column; ++row)
        {
            column_block.push_back(_map + row * _max_column + col);
        }

        _column_block[col] = column_block;
    }

    for(row = 0; row < _max_column; ++row)
    {
        CBlock row_block;

        for(col = 0; col < _max_column; ++col)
        {
            row_block.push_back(_map + row * _max_column + col);
        }

        _row_block[row] = row_block;
    }


    for(row = 0; row < _max_column; ++row)
    {
        for(col = 0; col < _max_column; ++col)
        {
            _xy_block[row / 3][col / 3].push_back(_map + row * _max_column + col);
        }
    }

    return;
}

bool CScene::setCurValue(const int nCurValue, int &nLastValue)
{
    auto point = _map[_cur_point.x + _cur_point.y * 9];
    if (point.state == State::ERASED)
    {
        nLastValue = point.value;
        setValue(nCurValue);
        return true;
    }
    else
        return false;
}

void CScene::setValue(const point_t& p, const int value)
{
    _map[p.x + p.y * 9].value = value;
}

void CScene::setValue(const int value)
{
    auto p = _cur_point;
    this->setValue(p, value);
}

// 选择count个格子清空
void CScene::eraseRandomGrids(const int count)
{
    point_value_t p = {UNSELECTED, State::ERASED};

    std::vector<int> v(81);
    for (int i = 0; i < 81; ++i) {
        v[i] = i;
    }

    for (int i = 0; i < count; ++i) {
        int r = random(0, static_cast<int>(v.size() - 1));
        _map[v[r]] = p;
        v.erase(v.begin() + r);
    }
}

bool CScene::isComplete()
{
    // 任何一个block未被填满，则肯定未完成
    for (size_t i = 0; i < 81; ++i)
    {
        if (_map[i].value == UNSELECTED)
            return false;
    }

    // 同时block里的数字还要符合规则
    for (int row = 0; row < 9; ++row)
    {
        for (int col = 0; col < 9; ++col)
        {
            if (!_row_block[row].isValid() || 
                !_column_block[col].isValid() || 
                !_xy_block[row / 3][col / 3].isValid())
                return false;
        }
    }

    return true;
}

namespace {

// V2 存档首行版本标识，用于拒绝旧版/非法存档
constexpr const char *kSaveMagic = "SUDOKU_SAVE_V2";

// 命令类型与存档整数值的显式映射，避免枚举重排破坏已有存档
int commandTypeToInt(CommandType type) {
    switch (type) {
    case CommandType::NUMBER:
        return 0;
    case CommandType::NOTE_TOGGLE:
        return 1;
    case CommandType::NOTE_CLEAR:
        return 2;
    }
    return 0;
}

bool intToCommandType(int value, CommandType &out) {
    switch (value) {
    case 0:
        out = CommandType::NUMBER;
        return true;
    case 1:
        out = CommandType::NOTE_TOGGLE;
        return true;
    case 2:
        out = CommandType::NOTE_CLEAR;
        return true;
    default:
        return false;
    }
}

} // namespace

// 新局保存：保持原版“不覆盖已有文件”的语义
bool CScene::save(const char *filename) {
  auto filepath = std::filesystem::path(filename);
  if (std::filesystem::exists(filepath)) {
    return false;
  }
  return writeSaveFile(filename);
}

// 无条件截断写入完整 V2 存档（覆盖场景复用）
bool CScene::writeSaveFile(const std::string &filename) {
    std::ofstream fs(filename, std::ios::trunc);
    if (!fs.is_open()) {
        return false;
    }

    // 版本标识
    fs << kSaveMagic << '\n';

    // 81 格：value state noteMask
    for (int i = 0; i < 81; i++) {
        fs << _map[i].value << ' ' << static_cast<int>(_map[i].state) << ' '
           << _notes[i] << '\n';
    }

    // 光标
    fs << _cur_point.x << ' ' << _cur_point.y << '\n';

    // 模式与候选提示开关
    fs << (this->_note_mode ? 1 : 0) << ' ' << (this->_show_candidates ? 1 : 0) << '\n';

    // 撤销栈与重做栈
    saveCommandList(fs, _vCommand);
    saveCommandList(fs, _vRedoCommand);

    // 写盘失败检测：任何写入错误都返回 false，避免误报保存成功
    fs.flush();
    bool ok = static_cast<bool>(fs);
    fs.close();
    if (fs.fail()) {
        ok = false;
    }
    return ok;
}

// 序列化一条命令栈：先写条数，再逐条写 7 个字段
void CScene::saveCommandList(std::ostream &os, std::vector<CCommand> &cmds) {
    os << cmds.size() << '\n';
    for (CCommand &command : cmds) {
        point_t point = command.getPoint();
        os << point.x << ' ' << point.y << ' '
           << command.getPreValue() << ' ' << command.getCurValue() << ' '
           << command.getPreNotes() << ' ' << command.getCurNotes() << ' '
           << commandTypeToInt(command.getType()) << '\n';
    }
}

// 反序列化一条命令栈
void CScene::loadCommandList(std::istream &is, std::vector<CCommand> &cmds) {
    size_t count = 0;
    is >> count;
    for (size_t i = 0; i < count && is; ++i) {
        point_t point;
        int preValue = 0, curValue = 0, preNotes = 0, curNotes = 0, typeInt = 0;
        is >> point.x >> point.y >> preValue >> curValue >> preNotes >> curNotes >> typeInt;
        CommandType type = CommandType::NUMBER;
        if (!is || !intToCommandType(typeInt, type)) {
            is.setstate(std::ios::failbit);
            break;
        }
        cmds.emplace_back(this, point, preValue, curValue,
                         static_cast<uint16_t>(preNotes),
                         static_cast<uint16_t>(curNotes), type);
    }
}

bool CScene::load(const char *filename) {
    auto filepath = std::filesystem::path(filename);
    if (!std::filesystem::exists(filepath)) {
        return false;
    }

    std::ifstream fs(filename);
    if (!fs.is_open()) {
        return false;
    }

    // 校验版本标识，不兼容旧版存档
    std::string magic;
    fs >> magic;
    if (magic != kSaveMagic) {
        return false;
    }

    // 读档前重置本局状态，避免重复加载累加命令栈
    _vCommand.clear();
    _vRedoCommand.clear();
    memset(_notes, 0, sizeof(_notes));

    // 81 格：value state noteMask
    for (int i = 0; i < 81; i++) {
        int value = 0, tmpState = 0, noteMask = 0;
        fs >> value >> tmpState >> noteMask;
        _map[i].value = value;
        _map[i].state = static_cast<State>(tmpState);
        _notes[i] = static_cast<uint16_t>(noteMask);
    }

    // 光标
    fs >> _cur_point.x >> _cur_point.y;

    // 模式与候选提示开关
    int noteMode = 0, showCandidates = 0;
    fs >> noteMode >> showCandidates;
    _note_mode = (noteMode != 0);
    _show_candidates = (showCandidates != 0);

    // 撤销栈与重做栈
    loadCommandList(fs, _vCommand);
    loadCommandList(fs, _vRedoCommand);

    if (!fs) {
        return false;
    }

    // 记录当前读档文件名，供后续“覆盖原存档”使用
    _loaded_filename = filename;
    return true;
}

void CScene::play()
{
    show();

    char key = '\0';
    while (1)
    {
        key = static_cast<char>(_getch());
        if (key >= '0' && key <= '9')
        {
            int inputValue = key - '0';
            if (_note_mode)
            {
                // 笔记模式：0 清空当前格笔记，1-9 切换该数字笔记
                CCommand oCommand(this, inputValue == 0 ? CommandType::NOTE_CLEAR
                                                         : CommandType::NOTE_TOGGLE);
                if (oCommand.execute(inputValue))
                {
                    _vCommand.push_back(std::move(oCommand));
                    _vRedoCommand.clear();  // 新有效编辑后重做栈失效
                }
                show();
                continue;
            }
            else
            {
                // 普通填写模式：填入/改写/清除正式数字
                CCommand oCommand(this);
                if (!oCommand.execute(inputValue))
                {
                    // 仅固定格给出提示；空格按 0、写入相同数字等无效操作静默
                    if (isFixedCell(_cur_point))
                    {
                        std::cout << "this number can't be modified." << std::endl;
                    }
                }
                else
                {
                    _vCommand.push_back(std::move(oCommand));  // 拷贝构造复制笔记快照
                    _vRedoCommand.clear();                     // 新有效编辑后重做栈失效
                    show();
                    continue;
                }
            }
        }
        if (key == keyMap->NOTE || key == 'N')
        {
            // 切换普通填写 / 笔记模式
            _note_mode = !_note_mode;
            show();
            continue;
        }
        if (key == keyMap->CANDIDATE || key == 'C')
        {
            // 开关候选数字提示
            _show_candidates = !_show_candidates;
            show();
            continue;
        }
        if (key == keyMap->ESC)
        {
            message(I18n::Instance().Get(I18n::Key::ASK_QUIT));
            std::string strInput;
            std::cin >> strInput;
            if (strInput[0] == 'y' || strInput[0] == 'Y')
            {
                message(I18n::Instance().Get(I18n::Key::ASK_SAVE));
                std::cin >> strInput;
                if (strInput[0] == 'y' || strInput[0] == 'Y')
                {
                    if (_loaded_filename.empty())
                    {
                        // 新局：保持原版逻辑，输入路径，不覆盖已有文件
                        do {
                            message(I18n::Instance().Get(I18n::Key::ASK_SAVE_PATH));
                            std::cin >> strInput;
                            if (!save(strInput.c_str())) {
                                message(I18n::Instance().Get(I18n::Key::FILE_EXIST_ERROR));
                            } else {
                                break;
                            }
                        } while (true);
                    }
                    else
                    {
                        // 读档局：选择覆盖原存档或另存为新文件
                        while (true)
                        {
                            message(I18n::Instance().Get(I18n::Key::ASK_SAVE_MODE));
                            std::cin >> strInput;
                            if (strInput == "1")
                            {
                                // 覆盖原存档：直接截断覆写
                                if (writeSaveFile(_loaded_filename)) {
                                    message(I18n::Instance().Get(I18n::Key::SAVE_SUCCESS));
                                } else {
                                    message(I18n::Instance().Get(I18n::Key::SAVE_FAIL));
                                }
                                break;
                            }
                            else if (strInput == "2")
                            {
                                // 另存为新文件：不允许静默覆盖已有文件
                                std::string newFile;
                                do {
                                    message(I18n::Instance().Get(I18n::Key::ASK_SAVE_PATH));
                                    std::cin >> newFile;
                                    if (std::filesystem::exists(std::filesystem::path(newFile))) {
                                        message(I18n::Instance().Get(I18n::Key::FILE_EXIST_ERROR));
                                    } else {
                                        break;
                                    }
                                } while (true);
                                if (writeSaveFile(newFile)) {
                                    _loaded_filename = newFile; // 后续覆盖将指向新文件
                                    message(I18n::Instance().Get(I18n::Key::SAVE_SUCCESS));
                                } else {
                                    message(I18n::Instance().Get(I18n::Key::SAVE_FAIL));
                                }
                                break;
                            }
                            else
                            {
                                message(I18n::Instance().Get(I18n::Key::INPUT_ERROR));
                            }
                        }
                    }
                }
                exit(0);
            } else {
              message(I18n::Instance().Get(I18n::Key::CONTINUE));
            }
        }
        else if (key == keyMap->U)
        {
          if (_vCommand.empty()) {
            message(I18n::Instance().Get(I18n::Key::UNDO_ERROR));
          } else {
            CCommand &oCommand = _vCommand.back();
            oCommand.undo();
            _vRedoCommand.push_back(oCommand);  // 撤销成功：压入重做栈
            _vCommand.pop_back();
            show();
          }
        }
        else if (key == keyMap->REDO)
        {
          if (_vRedoCommand.empty()) {
            message(I18n::Instance().Get(I18n::Key::REDO_ERROR));
          } else {
            CCommand &oCommand = _vRedoCommand.back();
            oCommand.redo();
            _vCommand.push_back(oCommand);  // 压回撤销栈
            _vRedoCommand.pop_back();
            show();
          }
        }
        else if (key == keyMap->LEFT)
        {
            _cur_point.x = (_cur_point.x - 1) < 0 ? 0 : _cur_point.x - 1;
            show();
        }
        else if (key == keyMap->RIGHT)
        {
            _cur_point.x = (_cur_point.x + 1) > 8 ? 8 : _cur_point.x + 1;
            show();
        }
        else if (key == keyMap->DOWN)
        {
            _cur_point.y = (_cur_point.y + 1) > 8 ? 8 : _cur_point.y + 1;
            show();
        }
        else if (key == keyMap->UP)
        {
            _cur_point.y = (_cur_point.y - 1) < 0 ? 0 : _cur_point.y - 1;
            show();
        }
        else if (key == keyMap->ENTER)
        {
          if (isComplete()) {
            message(I18n::Instance().Get(I18n::Key::CONGRATULATION));
            getchar();
            exit(0);
          } else {
            message(I18n::Instance().Get(I18n::Key::NOT_COMPLETED));
          }
        }
    }
}

// 一个场景可以多次被初始化
void CScene::generate()
{
    std::vector<std::vector<int>> matrix;
    for (int i = 0; i < 9; i++)
        matrix.push_back(std::vector<int>(9, 0));

    // 初始化三个nuit
    // 2 6 5 | 0 0 0 | 0 0 0
    // 3 4 1 | 0 0 0 | 0 0 0
    // 8 9 7 | 0 0 0 | 0 0 0
    // ---------------------
    // 0 0 0 | 1 9 4 | 0 0 0
    // 0 0 0 | 8 3 6 | 0 0 0
    // 0 0 0 | 5 2 7 | 0 0 0
    // ---------------------
    // 0 0 0 | 0 0 0 | 3 4 5
    // 0 0 0 | 0 0 0 | 9 6 2
    // 0 0 0 | 0 0 0 | 7 8 1
    for (int num = 0; num < 3; num++)
    {
        std::vector<int> unit = shuffle_unit();
        int start_index = num * 3;
        for (int i = start_index; i < start_index+3; i++)
            for (int j = start_index; j < start_index+3; j++)
            {
                matrix[i][j] = unit.back();
                unit.pop_back();
            }
    }

    // 统计空格数量
    std::vector<std::tuple<int, int>> box_list;
    for (int i = 0; i < 9; i++)
        for (int j = 0; j < 9; j++)
            if (matrix[i][j] == 0)
                box_list.push_back(std::make_tuple(i, j));

    // 逐个填充空格
    std::map<std::string, std::vector<int>> available_num {};
    int full_num = 0;
    int empty_num = static_cast<int>(box_list.size());
    while (full_num < empty_num)
    {
        std::tuple<int, int> position = box_list[full_num];
        int row = std::get<0>(position);
        int col = std::get<1>(position);
        std::vector<int> able_unit;
        std::string key = std::to_string(row) + "x" + std::to_string(col);
        if (available_num.find(key) == available_num.end())
        {
            // 九宫格
            able_unit = get_unit();
            for(int i=row/3*3; i<row/3*3+3; i++){
                for(int j=col/3*3; j<col/3*3+3; j++){
                    able_unit.erase(std::remove(able_unit.begin(), able_unit.end(), matrix[i][j]), able_unit.end());
                }
            }
            // 行
            for (int i = 0; i < 9; i++)
                if (matrix[row][i] != 0)
                    able_unit.erase(std::remove(able_unit.begin(), able_unit.end(), matrix[row][i]), able_unit.end());
            // 列
            for (int i = 0; i < 9; i++)
                if (matrix[i][col] != 0)
                    able_unit.erase(std::remove(able_unit.begin(), able_unit.end(), matrix[i][col]), able_unit.end());
            available_num[key] = able_unit;
        }
        else
        {
            able_unit = available_num[key];
        }

        // 如果没有可用的数字，则回溯
        if (available_num[key].size() <= 0)
        {
            full_num -= 1;
            if (available_num.find(key) != available_num.end())
                available_num.erase(key);
            matrix[row][col] = 0;
            continue;
        }
        else
        {
            matrix[row][col] = available_num[key].back();
            available_num[key].pop_back();
            full_num += 1;
        }

    }

    // 填入场景
    for (int row = 0; row < 9; ++row)
    {
        for (int col = 0; col < 9; ++col)
        {
            point_t point = {row, col};
            setValue(point, matrix[row][col]);
        }
    }

    assert(isComplete());

    return;
}

bool CScene::setPointValue(const point_t &stPoint, const int nValue)
{
    auto point = _map[stPoint.x + stPoint.y * 9];
    if (State::ERASED == point.state)
    {
        _cur_point = stPoint;
        setValue(nValue);
        return true;
    }
    else
        return false;
}

point_t CScene::getCurPoint()
{
    return _cur_point;
}

// 普通模式下编辑正式数字：写入前判断是否真实改变，并回填编辑前快照
bool CScene::applyNumberEdit(const point_t &p, int newValue, int &preValue, uint16_t &preNotes)
{
    const int idx = p.x + p.y * 9;
    point_value_t &ref = _map[idx];

    // 固定格不可编辑
    if (ref.state != State::ERASED)
        return false;

    // 空格按 0 或写入相同数字：状态未改变，不作为一步有效编辑
    if (ref.value == newValue)
        return false;

    preValue = ref.value;
    preNotes = _notes[idx];

    ref.value = newValue;
    if (newValue >= 1 && newValue <= 9)
    {
        // 填入正式数字的同时清除笔记，作为单步操作
        _notes[idx] = 0;
    }

    return true;
}

// 笔记模式下切换某数字笔记：仅可编辑空格生效，切换必然改变状态
bool CScene::applyNoteToggle(const point_t &p, int num, uint16_t &preNotes)
{
    if (!isEditable(p))
        return false;

    if (num < 1 || num > 9)
        return false;

    const int idx = p.x + p.y * 9;
    preNotes = _notes[idx];
    _notes[idx] ^= static_cast<uint16_t>(1u << (num - 1));
    return true;
}

// 笔记模式下清空当前格全部笔记：空笔记不入栈
bool CScene::applyNoteClear(const point_t &p, uint16_t &preNotes)
{
    if (!isEditable(p))
        return false;

    const int idx = p.x + p.y * 9;
    if (_notes[idx] == 0)
        return false;

    preNotes = _notes[idx];
    _notes[idx] = 0;
    return true;
}

// 撤销时同时恢复正式数字、笔记，并把光标移回编辑发生的位置
bool CScene::restoreCell(const point_t &p, int value, uint16_t noteMask)
{
    const int idx = p.x + p.y * 9;

    // 防御损坏存档中的命令改写到固定格
    if (_map[idx].state != State::ERASED)
        return false;

    _map[idx].value = value;
    _notes[idx] = noteMask;
    _cur_point = p;
    return true;
}

bool CScene::isFixedCell(const point_t &p) const
{
    return _map[p.x + p.y * 9].state != State::ERASED;
}

uint16_t CScene::getNoteMask(const point_t &p) const
{
    return _notes[p.x + p.y * 9];
}

// 计算某可填写空格的全部候选数字（1-9 中在行/列/宫内均未出现的数字）
std::vector<int> CScene::getCandidates(const point_t &p) const
{
    bool used[10] = {false};

    const CBlock &row_block = _row_block[p.y];
    const CBlock &column_block = _column_block[p.x];
    const CBlock &xy_block = _xy_block[p.y / 3][p.x / 3];

    for (int i = 0; i < 9; ++i)
    {
        int v = row_block.getNumberValue(i);
        if (v >= 1 && v <= 9) used[v] = true;

        v = column_block.getNumberValue(i);
        if (v >= 1 && v <= 9) used[v] = true;

        v = xy_block.getNumberValue(i);
        if (v >= 1 && v <= 9) used[v] = true;
    }

    std::vector<int> candidates;
    for (int n = 1; n <= 9; ++n)
    {
        if (!used[n]) candidates.push_back(n);
    }
    return candidates;
}

// 判断某格是否为可编辑空格：初始被擦除且尚未填入正式数字
bool CScene::isEditable(const point_t &p) const
{
    const point_value_t &pv = _map[p.x + p.y * 9];
    return pv.state == State::ERASED && pv.value == 0;
}


// 获取某格的全部笔记数字（升序）
std::vector<int> CScene::getNotes(const point_t &p) const
{
    std::vector<int> notes;
    uint16_t mask = _notes[p.x + p.y * 9];
    for (int n = 1; n <= 9; ++n)
    {
        if (mask & static_cast<uint16_t>(1u << (n - 1)))
            notes.push_back(n);
    }
    return notes;
}

// 棋盘下方状态栏：显示当前编辑模式、当前格笔记，以及候选提示开关状态与候选数字
void CScene::printStatusBar() const
{
    const I18n &i18n = I18n::Instance();

    // 1) 当前编辑模式（品红色），与其它信息区分
    std::cout << Color::Modifier(Color::BOLD, Color::BG_DEFAULT, Color::FG_MAGENTA)
              << i18n.Get(I18n::Key::MODE_LABEL) << ": "
              << (this->_note_mode ? i18n.Get(I18n::Key::MODE_NOTE)
                                   : i18n.Get(I18n::Key::MODE_NORMAL))
              << "  (" << i18n.Get(I18n::Key::MODE_TOGGLE_TIP) << ")"
              << Color::Modifier() << std::endl;

    // 2) 当前格笔记（黄色），与正式数字、系统候选明确区分
    std::cout << Color::Modifier(Color::BOLD, Color::BG_DEFAULT, Color::FG_YELLOW)
              << i18n.Get(I18n::Key::NOTE_LABEL) << ": ";
    if (isEditable(_cur_point))
    {
        std::vector<int> notes = getNotes(_cur_point);
        if (notes.empty())
        {
            std::cout << i18n.Get(I18n::Key::NOTE_EMPTY);
        }
        else
        {
            for (size_t i = 0; i < notes.size(); ++i)
            {
                if (i > 0) std::cout << ' ';
                std::cout << notes[i];
            }
        }
    }
    else
    {
        // 固定格或已填正式数字格：无可记录笔记
        std::cout << i18n.Get(I18n::Key::NOTE_NONE);
    }
    std::cout << Color::Modifier() << std::endl;

    // 3) 候选数字提示（青色），保持原有逻辑
    std::cout << Color::Modifier(Color::BOLD, Color::BG_DEFAULT, Color::FG_CYAN)
              << i18n.Get(I18n::Key::CANDIDATE_HINT) << ": "
              << (this->_show_candidates ? i18n.Get(I18n::Key::CANDIDATE_ON)
                                         : i18n.Get(I18n::Key::CANDIDATE_OFF))
              << "  (" << i18n.Get(I18n::Key::CANDIDATE_TOGGLE_TIP) << ")"
              << Color::Modifier();

    if (this->_show_candidates)
    {
        const point_value_t &cur = _map[_cur_point.x + _cur_point.y * 9];
        if (cur.state == State::ERASED && cur.value == 0)
        {
            // 光标位于可填写空格：显示候选数字（冲突导致为空时显示“无”）
            std::vector<int> candidates = getCandidates(_cur_point);
            std::cout << " | " << i18n.Get(I18n::Key::CANDIDATE_LABEL) << ": ";
            if (candidates.empty())
            {
                std::cout << i18n.Get(I18n::Key::CANDIDATE_EMPTY);
            }
            else
            {
                for (size_t i = 0; i < candidates.size(); ++i)
                {
                    if (i > 0) std::cout << ' ';
                    std::cout << candidates[i];
                }
            }
        }
        else
        {
            // 固定格或已填正式数字格：不显示空格候选数
            std::cout << " | " << i18n.Get(I18n::Key::CANDIDATE_NONE);
        }
    }

    std::cout << std::endl;
}
