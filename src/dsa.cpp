#include "dsa.h"

#include <algorithm>
#include <QDate>

static QString trimText(const QString &text) {
    return text.trimmed();
}

static bool sameTextIgnoringCase(const QString &firstText, const QString &secondText) {
    return firstText.compare(secondText, Qt::CaseInsensitive) == 0;
}

static bool isBlankText(const QString &text) {
    return text.trimmed().isEmpty();
}

static bool sameOrAny(const QString &requiredText, const QString &studentText) {
    const QString cleanRequiredText = trimText(requiredText);
    const QString cleanStudentText = trimText(studentText);

    return cleanRequiredText.isEmpty() ||
           sameTextIgnoringCase(cleanRequiredText, "Any") ||
           sameTextIgnoringCase(cleanStudentText, "Any") ||
           sameTextIgnoringCase(cleanRequiredText, cleanStudentText);
}

static QString normalizedDegree(const QString &degreeText) {
    const QString cleanDegree = trimText(degreeText);

    if (sameTextIgnoringCase(cleanDegree, "High School")) {
        return "High School";
    }
    if (sameTextIgnoringCase(cleanDegree, "Bachelor") ||
        sameTextIgnoringCase(cleanDegree, "Bachelors")) {
        return "Bachelors";
    }
    if (sameTextIgnoringCase(cleanDegree, "Master") ||
        sameTextIgnoringCase(cleanDegree, "Masters")) {
        return "Masters";
    }
    if (sameTextIgnoringCase(cleanDegree, "PhD") ||
        sameTextIgnoringCase(cleanDegree, "Doctorate")) {
        return "PhD";
    }
    if (sameTextIgnoringCase(cleanDegree, "Other")) {
        return "Other";
    }

    return cleanDegree;
}

static bool sameDegreeOrAny(const QString &requiredText,
                            const QString &studentText) {
    const QString cleanRequiredText = trimText(requiredText);

    return cleanRequiredText.isEmpty() ||
           sameTextIgnoringCase(cleanRequiredText, "Any") ||
           sameTextIgnoringCase(normalizedDegree(cleanRequiredText),
                                normalizedDegree(studentText));
}

static QString targetDegreeForStudent(const QString &currentDegree) {
    const QString cleanDegree = normalizedDegree(currentDegree);

    if (sameTextIgnoringCase(cleanDegree, "High School")) {
        return "Bachelors";
    }
    if (sameTextIgnoringCase(cleanDegree, "Bachelors")) {
        return "Masters";
    }
    if (sameTextIgnoringCase(cleanDegree, "Masters")) {
        return "PhD";
    }
    if (sameTextIgnoringCase(cleanDegree, "Other") ||
        sameTextIgnoringCase(cleanDegree, "PhD")) {
        return "";
    }

    return cleanDegree;
}

static QDate readDeadline(const QString &deadlineText) {
    return QDate::fromString(deadlineText, "yyyy-MM-dd");
}

static bool deadlineComesBefore(const QString &firstDeadline,
                                const QString &secondDeadline) {
    const QDate firstDate = readDeadline(firstDeadline);
    const QDate secondDate = readDeadline(secondDeadline);

    if (!firstDate.isValid()) {
        return false;
    }

    if (!secondDate.isValid()) {
        return true;
    }

    return firstDate < secondDate;
}

QVector<Scholarship> DSA::search(const QVector<Scholarship> &items,
                                 const QString &keyword) {
    QVector<Scholarship> matchingScholarships;
    const QString cleanKeyword = trimText(keyword);

    if (cleanKeyword.isEmpty()) {
        return items;
    }

    for (const Scholarship &scholarship : items) {
        const QStringList searchableFields = {
            scholarship.name, scholarship.provider, scholarship.country,
            scholarship.degreeLevel, scholarship.field, scholarship.funding
        };
        const bool scholarshipMatches = std::any_of(
            searchableFields.cbegin(), searchableFields.cend(),
            [&cleanKeyword](const QString &field) {
                return field.contains(cleanKeyword, Qt::CaseInsensitive);
            });

        if (scholarshipMatches) {
            matchingScholarships.push_back(scholarship);
        }
    }

    return matchingScholarships;
}

QVector<Scholarship> DSA::filterForStudent(const StudentProfile &student,
                                           const QVector<Scholarship> &items) {
    QVector<Scholarship> matchingScholarships;
    const QString wantedDegree = targetDegreeForStudent(student.degreeLevel);

    for (const Scholarship &scholarship : items) {
        const bool degreeMatches = wantedDegree.isEmpty() ||
            sameDegreeOrAny(scholarship.degreeLevel, wantedDegree);
        const bool fieldMatches = sameOrAny(scholarship.field, student.field);

        if (degreeMatches && fieldMatches) {
            matchingScholarships.push_back(scholarship);
        }
    }

    return matchingScholarships;
}

QVector<Scholarship> DSA::sortByDeadline(QVector<Scholarship> items) {
    std::stable_sort(items.begin(), items.end(),
                     [](const Scholarship &first, const Scholarship &second) {
        return deadlineComesBefore(first.deadline, second.deadline);
    });
    return items;
}

QVector<EligibilityResult> DSA::match(const StudentProfile &student,
                                      const QVector<Scholarship> &items) {
    QVector<EligibilityResult> results;
    const QDate today = QDate::currentDate();
    const QString requiredDegree = targetDegreeForStudent(student.degreeLevel);

    for (const Scholarship &scholarship : items) {
        EligibilityResult result;
        result.scholarshipId = scholarship.id;
        result.scholarshipName = scholarship.name;

        bool didNotMatch = false;
        bool needsMoreInformation = false;
        int matchScore = 0;

        const QDate deadline = readDeadline(scholarship.deadline);
        if (deadline.isValid() && deadline < today) {
            result.status = "Expired";
            result.reasons.push_back("The listed deadline has passed.");
            results.push_back(result);
            continue;
        }

        if (isBlankText(student.nationality)) {
            needsMoreInformation = true;
            result.reasons.push_back(
                "Add your nationality to check this requirement.");
        } else if (!sameOrAny(scholarship.nationality, student.nationality)) {
            didNotMatch = true;
            result.reasons.push_back(
                "Nationality does not match the listed requirement.");
        } else {
            matchScore += 25;
        }

        if (!requiredDegree.isEmpty() &&
            !sameDegreeOrAny(scholarship.degreeLevel, requiredDegree)) {
            didNotMatch = true;
            result.reasons.push_back("Degree level does not match.");
        } else {
            matchScore += 25;
        }

        if (student.gpa <= 0.0) {
            needsMoreInformation = true;
            result.reasons.push_back(
                "Add your GPA to check the academic threshold.");
        } else if (student.gpa < scholarship.minimumGpa) {
            didNotMatch = true;
            result.reasons.push_back(
                QString("GPA is below the listed minimum (%1).")
                    .arg(scholarship.minimumGpa));
        } else {
            matchScore += 25;
        }

        if (!sameOrAny(scholarship.field, student.field)) {
            didNotMatch = true;
            result.reasons.push_back("Field of study does not match.");
        } else {
            matchScore += 15;
        }

        if (sameTextIgnoringCase(trimText(student.preferredCountry), "Any") ||
            sameTextIgnoringCase(trimText(scholarship.country),
                                 trimText(student.preferredCountry)) ||
            sameTextIgnoringCase(trimText(scholarship.country), "Europe")) {
            matchScore += 10;
        }

        if (didNotMatch) {
            result.status = "Not eligible";
        } else if (needsMoreInformation) {
            result.status = "Needs information";
        } else {
            result.status = "Eligible (criteria match)";
        }

        result.relevanceScore = matchScore;

        if (result.reasons.isEmpty()) {
            result.reasons.push_back(
                "No mismatch found in the fields currently checked.");
        }

        results.push_back(result);
    }

    const auto isEligible = [](const EligibilityResult &result) {
        return result.status == "Eligible (criteria match)";
    };
    std::stable_partition(results.begin(), results.end(), isEligible);

    auto groupStart = results.begin();
    while (groupStart != results.end()) {
        auto groupEnd = std::find_if(
            groupStart, results.end(),
            [&groupStart](const EligibilityResult &result) {
                return result.status != groupStart->status;
            });
        std::stable_sort(groupStart, groupEnd,
                         [](const EligibilityResult &first,
                            const EligibilityResult &second) {
            return first.relevanceScore > second.relevanceScore;
        });
        groupStart = groupEnd;
    }

    return results;
}

QVector<int> DSA::relatedScholarshipsByField(const QVector<Scholarship> &items,
                                             const QString &field) {
    QVector<int> relatedScholarshipIds;
    const QString wantedField = trimText(field);

    for (const Scholarship &scholarship : items) {
        if (sameTextIgnoringCase(trimText(scholarship.field), wantedField)) {
            relatedScholarshipIds.push_back(scholarship.id);
        }
    }

    return relatedScholarshipIds;
}
