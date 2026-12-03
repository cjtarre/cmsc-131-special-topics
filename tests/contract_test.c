#include <stdio.h>
#include "evidence.h"
_Static_assert(sizeof(void *)==4,"Use the 32-bit Windows compiler");
int main(void)
{
    int failures=0;
    TleClaim claim={1,TLE_ENTRY,1,1,540,600,0,0};
    TleEvidence evidence={1,TLE_ENTRY,1,1,582,582,0,0};
    for (int kind=TLE_PRESENCE;kind<=TLE_IDENTITY;++kind) {
        for (int negated=0;negated<=1;++negated) {
            for (int variant=0;variant<8;++variant) {
                int32_t expected,actual;
                claim=(TleClaim){1,kind,1,1,540,600,17,negated};
                evidence=(TleEvidence){1,kind,1,1,530,610,17,0};
                if (kind==TLE_ENTRY) { evidence.start_minute=evidence.end_minute=582; }
                if (variant==1) { evidence.person_id=2; }
                if (variant==2) { evidence.location_id=2; }
                if (variant==3) { evidence.start_minute=evidence.end_minute=601; }
                if (variant==4) { evidence.start_minute=evidence.end_minute=540; }
                if (variant==5) { evidence.start_minute=evidence.end_minute=600; }
                if (variant==6) { evidence.observed_identity=18; }
                if (variant==7) { claim.negated=3; }
                expected=tle_evaluate_link_reference(&claim,&evidence);
                actual=tle_evaluate_link_asm(&claim,&evidence);
                if (actual!=expected) { ++failures; }
                printf("%s kind %d negated %d variant %d\n",actual==expected ? "PASS" : "FAIL",kind,negated,variant);
            }
        }
    }
    if (tle_evaluate_link_asm(NULL,&evidence)!=TLE_INSUFFICIENT ||
        tle_evaluate_link_asm(&claim,NULL)!=TLE_INSUFFICIENT) { ++failures; }
    for (int a=-1;a<=3;++a) {
        for (int b=-1;b<=3;++b) {
            int expected=a>=0 && a<=2 && a==b;
            if (tle_interpretation_matches_asm(a,b)!=expected) { ++failures; }
        }
    }
    printf("%d failure(s) in NASM classification and interpretation parity checks.\n",failures);
    return failures ? 1 : 0;
}
