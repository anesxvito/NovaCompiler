#pragma once
#include <string>
#include <vector>
#include <memory>

enum class TypeKind {
    INT, FLOAT, STRING, BOOL, VOID, NIL,
    FUNCTION, STRUCT, ARRAY, GENERIC, UNKNOWN
};

class Type {
public:
    TypeKind kind;

    // For function types
    std::vector<std::shared_ptr<Type>> paramTypes;
    std::shared_ptr<Type> returnType;

    // For struct types
    std::string structName;
    struct StructField {
        std::string name;
        std::shared_ptr<Type> type;
        int offset;  // Offset in bytes from start of struct
    };
    std::vector<StructField> structFields;

    // For array types
    std::shared_ptr<Type> elementType;

    Type(TypeKind kind) : kind(kind) {}

    static std::shared_ptr<Type> Int() {
        return std::make_shared<Type>(TypeKind::INT);
    }

    static std::shared_ptr<Type> Float() {
        return std::make_shared<Type>(TypeKind::FLOAT);
    }

    static std::shared_ptr<Type> String() {
        return std::make_shared<Type>(TypeKind::STRING);
    }

    static std::shared_ptr<Type> Bool() {
        return std::make_shared<Type>(TypeKind::BOOL);
    }

    static std::shared_ptr<Type> Void() {
        return std::make_shared<Type>(TypeKind::VOID);
    }

    static std::shared_ptr<Type> Nil() {
        return std::make_shared<Type>(TypeKind::NIL);
    }

    static std::shared_ptr<Type> Function(std::vector<std::shared_ptr<Type>> params,
                                          std::shared_ptr<Type> ret) {
        auto type = std::make_shared<Type>(TypeKind::FUNCTION);
        type->paramTypes = params;
        type->returnType = ret;
        return type;
    }

    static std::shared_ptr<Type> Unknown() {
        return std::make_shared<Type>(TypeKind::UNKNOWN);
    }

    static std::shared_ptr<Type> Struct(const std::string& name,
                                        const std::vector<StructField>& fields) {
        auto type = std::make_shared<Type>(TypeKind::STRUCT);
        type->structName = name;
        type->structFields = fields;
        return type;
    }

    static std::shared_ptr<Type> Array(std::shared_ptr<Type> elemType) {
        auto type = std::make_shared<Type>(TypeKind::ARRAY);
        type->elementType = elemType;
        return type;
    }

    bool equals(const Type& other) const {
        if (kind != other.kind) return false;
        if (kind == TypeKind::FUNCTION) {
            if (paramTypes.size() != other.paramTypes.size()) return false;
            for (size_t i = 0; i < paramTypes.size(); i++) {
                if (!paramTypes[i]->equals(*other.paramTypes[i])) return false;
            }
            return returnType->equals(*other.returnType);
        }
        if (kind == TypeKind::STRUCT) {
            return structName == other.structName;
        }
        if (kind == TypeKind::ARRAY) {
            return elementType && other.elementType && elementType->equals(*other.elementType);
        }
        return true;
    }

    std::string toString() const {
        switch (kind) {
            case TypeKind::INT: return "int";
            case TypeKind::FLOAT: return "float";
            case TypeKind::STRING: return "string";
            case TypeKind::BOOL: return "bool";
            case TypeKind::VOID: return "void";
            case TypeKind::NIL: return "nil";
            case TypeKind::FUNCTION: {
                std::string result = "fn(";
                for (size_t i = 0; i < paramTypes.size(); i++) {
                    if (i > 0) result += ", ";
                    result += paramTypes[i]->toString();
                }
                result += ") -> " + returnType->toString();
                return result;
            }
            case TypeKind::STRUCT: return structName;
            case TypeKind::ARRAY:
                return "[" + (elementType ? elementType->toString() : "?") + "]";
            case TypeKind::UNKNOWN: return "?";
            default: return "unknown";
        }
    }
};
