// MIT License
// Copyright (c) 2026 nessie1980 (nessie1980@gmx.de)
#pragma once

#include <QCoreApplication>
#include <QString>

/**
 * @brief Checks the format and the check digit of an ISIN (since v1.36.1).
 *
 * Header-only, stateless, without database or network — like NumberParser
 * and ValueFormatter. Used by the share dialogs (ISIN is mandatory since the
 * ticker list, see ARCHITECTURE.md, "Ticker-Liste je ISIN (EODHD)"); until
 * now only duplicates were checked, never the check digit.
 *
 * Structure of an ISIN (ISO 6166), 12 characters:
 * - 2 letters: country code (e.g. DE, US, IE, LU)
 * - 9 letters or digits: national number (in Germany: 000 + WKN)
 * - 1 digit: check digit
 *
 * Check digit: every letter becomes two digits (A=10 … Z=35), digits stay
 * as they are. On the resulting string of digits the Luhn algorithm runs
 * from the right: every second digit starting with the rightmost is
 * doubled (digit sum taken for results above 9), all digits are added, and
 * the check digit is what is missing to the next multiple of ten.
 *
 * Example DE0007164600 (SAP): "DE000716460" -> "1314000716460" -> check digit 0.
 *
 * Input is compared after normalized(): surrounding spaces removed, letters
 * upper case. Spaces inside the ISIN are not accepted.
 */
class IsinValidator
{
public:
    /// Trimmed and upper case — the form in which an ISIN is stored.
    static QString normalized(const QString& isin)
    {
        return isin.trimmed().toUpper();
    }

    /// 2 letters + 9 letters/digits + 1 digit (after normalized()).
    static bool hasValidFormat(const QString& isin)
    {
        const QString value = normalized(isin);
        if (value.size() != 12)
            return false;
        for (int i = 0; i < 12; ++i) {
            const QChar ch = value.at(i);
            const bool letter = ch >= QLatin1Char('A') && ch <= QLatin1Char('Z');
            const bool digit  = ch >= QLatin1Char('0') && ch <= QLatin1Char('9');
            if (i < 2 && !letter)
                return false;
            if (i >= 2 && i < 11 && !letter && !digit)
                return false;
            if (i == 11 && !digit)
                return false;
        }
        return true;
    }

    /**
     * @brief Check digit computed from the first 11 characters.
     * @return 0 … 9, or -1 if the format is invalid.
     */
    static int computeCheckDigit(const QString& isin)
    {
        const QString value = normalized(isin);
        if (!hasValidFormat(value))
            return -1;

        QString digits;
        digits.reserve(22);
        for (int i = 0; i < 11; ++i) {
            const QChar ch = value.at(i);
            if (ch.isDigit())
                digits.append(ch);
            else
                digits.append(QString::number(ch.unicode() - 'A' + 10));
        }

        int sum = 0;
        for (int pos = 0; pos < digits.size(); ++pos) {
            // pos 0 is the rightmost digit of the payload -> doubled.
            int digit = digits.at(digits.size() - 1 - pos).digitValue();
            if (pos % 2 == 0) {
                digit *= 2;
                if (digit > 9)
                    digit -= 9;
            }
            sum += digit;
        }
        return (10 - sum % 10) % 10;
    }

    /// Format valid and the last digit matches computeCheckDigit().
    static bool isValid(const QString& isin)
    {
        const int expected = computeCheckDigit(isin);
        if (expected < 0)
            return false;
        return normalized(isin).at(11).digitValue() == expected;
    }

    /**
     * @brief Reason why @p isin is not valid, empty if it is.
     *
     * For the status lines of the dialogs: "format" and "check digit" are
     * told apart, because a typo in the last digit is the common case.
     */
    static QString errorText(const QString& isin)
    {
        if (normalized(isin).isEmpty())
            return QCoreApplication::translate("IsinValidator", "Bitte eine ISIN eingeben.");
        if (!hasValidFormat(isin))
            return QCoreApplication::translate("IsinValidator",
                "Die ISIN muss aus 2 Buchstaben, 9 Buchstaben oder Ziffern und "
                "1 Prüfziffer bestehen (12 Zeichen).");
        if (!isValid(isin))
            return QCoreApplication::translate("IsinValidator",
                "Die Prüfziffer der ISIN stimmt nicht (erwartet %1).")
                .arg(computeCheckDigit(isin));
        return {};
    }
};
