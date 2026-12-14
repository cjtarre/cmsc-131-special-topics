; Shared with include/evidence.h. Keep these values and offsets synchronized.
; Each record has eight signed 32-bit fields; each field occupies four bytes.

; Evaluation results
%define TLE_PENDING       -1             ; Evaluator is not available yet
%define TLE_SUPPORTS       0             ; Evidence supports the claim
%define TLE_CONTRADICTS    1             ; Evidence contradicts the claim
%define TLE_INSUFFICIENT   2             ; Evidence cannot settle the claim

; Record kinds
%define TLE_PRESENCE       1             ; Presence during a time interval
%define TLE_ENTRY          2             ; Entry at a single recorded time
%define TLE_IDENTITY       3             ; Identity or value of a subject

; Field offsets, in bytes from the start of a claim or evidence record
%define REC_ID             0             ; Unique record ID
%define REC_KIND           4             ; Presence, Entry, or Identity
%define REC_PERSON         8             ; Person or subject being checked
%define REC_LOCATION      12             ; Location for Presence/Entry records
%define REC_START         16             ; Inclusive start minute, 0-1439
%define REC_END           20             ; Inclusive end minute, 0-1439
%define REC_IDENTITY      24             ; Expected or observed identity/value
%define CLAIM_NEGATED     28             ; Claim only: 0 = positive, 1 = denial

; Total record size, not a field offset
%define RECORD_SIZE       32             ; Eight fields multiplied by four bytes
