#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>

namespace eui::json {

/** @brief JSON 节点实际类型；Invalid 表示无效视图。 */
enum class Type {
    Invalid /**< 无效 JSON 视图。 */,
    Null /**< JSON null。 */,
    Boolean /**< JSON 布尔值。 */,
    SignedInteger /**< 有符号整数。 */,
    UnsignedInteger /**< 无符号整数。 */,
    Real /**< 浮点数。 */,
    String /**< UTF-8 字符串。 */,
    Array /**< 有序数组。 */,
    Object /**< 键值对象。 */
};

/** @brief JSON 解析错误；包含错误码、UTF-8 字节偏移与说明。 */
struct ParseError {
    /** @brief 错误类别或错误码。 */
    int code = 0;
    /** @brief 解析失败处的 UTF-8 字节偏移。 */
    std::size_t offset = 0;
    /** @brief 解析器提供的错误说明。 */
    std::string message;

    /** @brief 查询是否存在解析错误；错误码非零时为 true。 */
    explicit operator bool() const { return code != 0; }
};

// A non-owning view. Values remain valid until their Document is reparsed or
// the document storage is destroyed.
/** @brief 非拥有的 JSON 节点视图；有效期受源 Document 的存储与重解析约束。 */
class Value {
public:
    /** @brief 非拥有的 JSON 节点视图；有效期受源 Document 的存储与重解析约束。 */
    Value() = default;

    /** @brief 查询是否持有非空 JSON 节点视图；JSON null 仍是有效节点。 */
    bool valid() const;
    /** @brief 查询当前对象类型。 */
    Type type() const;
    /** @brief 查询节点是否为 JSON null；无效节点不是 null。 */
    bool isNull() const;
    /** @brief 读取数组长度或对象成员数；其他节点返回 0。 */
    std::size_t size() const;

    /** @brief 读取 JSON 布尔值；类型不匹配返回 false。 */
    bool boolean(bool& output) const;
    /** @brief 读取有符号整数；类型或范围不匹配返回 false。 */
    bool signedInteger(std::int64_t& output) const;
    /** @brief 读取无符号整数；类型或范围不匹配返回 false。 */
    bool unsignedInteger(std::uint64_t& output) const;
    /** @brief 读取数值为 double；类型不匹配返回 false。 */
    bool number(double& output) const;
    /** @brief 复制节点字符串到输出参数；类型不匹配返回 false。 */
    bool string(std::string& output) const;

    /** @brief 按从 0 开始的数组索引取得借用节点；越界返回无效 Value。 */
    Value at(std::size_t index) const;
    /** @brief 按对象键读取非拥有节点；键不存在或不是对象时返回无效 Value。 */
    Value get(const std::string& key) const;
    /**
     * @brief 按 JSON Pointer 路径读取借用节点；路径不存在返回无效 Value。
     * @param jsonPointer JSON Pointer 路径；空字符串指向当前节点。
     * @return 借用节点；不存在或路径无效时返回无效 Value。
     */
    Value atPointer(const std::string& jsonPointer) const;

private:
    explicit Value(void* value) : value_(value) {}
    void* value_ = nullptr;

    friend class Document;
};

/** @brief 拥有 JSON 文档存储；重解析或销毁使此前取得的 Value 视图失效。 */
class Document {
public:
    /** @brief 拥有 JSON 文档存储；重解析或销毁使此前取得的 Value 视图失效。 */
    Document();
    /** @brief 释放当前对象拥有的资源；此前借用的内部引用不再有效。 */
    ~Document();

    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Document(const Document&) = delete;
    /** @brief 禁止复制拥有资源的对象，避免重复释放。 */
    Document& operator=(const Document&) = delete;
    /** @brief 转移对象所持资源；源对象不再拥有已转出的资源。 */
    Document(Document&&) noexcept;
    /** @brief 替换当前对象的值或转移资源；返回当前对象引用。 */
    Document& operator=(Document&&) noexcept;

    /**
     * @brief 解析 UTF-8 JSON，替换已有文档；无论成功与否，旧 Value 视图都不应继续使用。
     * @param text 待解析的完整 JSON UTF-8 文本。
     * @return 成功返回 true；失败原因见 error()。
     * @warning 此次调用会替换文档存储，不得继续使用此前取得的 Value。
     */
    bool parse(const std::string& text);
    /** @brief 查询当前文档是否成功解析并持有有效根节点。 */
    bool valid() const;
    /** @brief 借用最近一次失败的错误信息；后续操作可能更新其内容。 */
    const ParseError& error() const;
    /** @brief 取得文档根节点的非拥有视图；源文档重解析或销毁后失效。 */
    Value root() const;
    /** @brief 按 JSON Pointer 路径读取借用节点；路径不存在返回无效 Value。 */
    Value atPointer(const std::string& jsonPointer) const;

    /** @brief 按 JSON Pointer 读取字符串；bool 重载报告是否成功，值重载失败返回空串。 */
    bool stringAt(const std::string& jsonPointer, std::string& output) const;
    /** @brief 按 JSON Pointer 读取字符串；bool 重载报告是否成功，值重载失败返回空串。 */
    std::string stringAt(const std::string& jsonPointer) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace eui::json
