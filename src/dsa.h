#ifndef DSA_H
#define DSA_H

#include "models.h"
#include <QVector>

class DSA {
public:
    static QVector<Scholarship> search(const QVector<Scholarship> &items,
                                       const QString &keyword);
    static QVector<Scholarship> filterForStudent(const StudentProfile &student,
                                                 const QVector<Scholarship> &items);
    static QVector<Scholarship> sortByDeadline(QVector<Scholarship> items);
    static QVector<EligibilityResult> match(const StudentProfile &student,
                                            const QVector<Scholarship> &items);
    static QVector<int> relatedScholarshipsByField(const QVector<Scholarship> &items,
                                                    const QString &field);
};

#endif
