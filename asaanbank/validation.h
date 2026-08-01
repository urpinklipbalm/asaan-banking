// Shared input and business-rule checks, used by both the Admin and ATM
// modules so validation logic lives in exactly one place.
#pragma once
#include <string>

namespace Validation {
    bool isValidName(const std::string& name);
    bool isValidPhone(const std::string& phone);

    // Numeric, exactly PIN_LENGTH digits (see utils.h).
    bool isValidPin(const std::string& pin);

    // Parses s as a decimal amount; true only if it's a well-formed number
    // greater than zero. On success, the parsed value is written to
    // outAmount.
    bool isValidAmountString(const std::string& s, double& outAmount);

    bool isValidAccountType(const std::string& s); // "savings" or "current" (case-insensitive)

    // Digits only, 1-9 characters (also protects std::stol at the call
    // site from overflowing on a garbage/pasted long digit string).
    bool isValidAccountNumberString(const std::string& s);

    // Strict "YYYY-MM-DD" check (4 digits, dash, 2 digits, dash, 2 digits).
    // Used by Admin::searchFilterTransactions for date-range filtering.
    bool isValidDateString(const std::string& s);
}
