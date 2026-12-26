#ifndef C6_BILLING_H
#define C6_BILLING_H


#ifdef __cplusplus
extern "C" {
#endif
#include "common.h"

/* 计费分摊、缴费确认与规则对比 */

int cmpRemainder(const void *a, const void *b);
int allocateByLargestRemainder(long long total, const long long weights[],
                               int n, long long out[]);
int generateBills(const char *roomNo, const char *month);
int markBillPaid(const char *roomNo, const char *month, const char *id,
                 const User *opUser);
int compareAllocationRules(const char *roomNo, const char *month,
                           RuleCompareOut *out, int maxCount);

#ifdef __cplusplus
}
#endif

#endif
