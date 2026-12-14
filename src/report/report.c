/* Format a report snapshot, protect unfinished solutions, and save through a temporary file before replacing the destination. */
/* Define _POSIX_C_SOURCE for later compilation; uses of the name expand to the value/body below. */
#define _POSIX_C_SOURCE 200809L
#include "report.h"                                     /* Import report.h needed by this file. */
#include <limits.h>                                     /* Import limits.h needed by this file. */
#include <stdarg.h>                                     /* Import stdarg.h needed by this file. */
#include <stdio.h>                                      /* Import stdio.h needed by this file. */
#include <stdlib.h>                                     /* Import stdlib.h needed by this file. */
#include <string.h>                                     /* Import string.h needed by this file. */

/* Define MAX_PATH_BUFFER for later compilation; uses of the name expand to the value/body below. */
#define MAX_PATH_BUFFER 280
/* Compile this block only when the named platform/feature macro is defined. */
#ifdef _WIN32
#include <windows.h>                                    /* Import windows.h needed by this file. */
#else                                                   /* Use the alternate compile-time implementation. */
#include <unistd.h>                                     /* Import unistd.h needed by this file. */
#endif                                                  /* End this compile-time branch or include guard. */

/* Start a structure type: these named fields travel together. */
typedef struct {
    /* Declare or initialize the local/shared value used by the following operations. */
    char *buffer;
    /* Amount of allocated storage, not necessarily the amount currently used. */
    size_t capacity;
    size_t used;                                        /* Amount of output/storage used so far. */
    /* Whether a formatting/allocation-related step reported failure. */
    int failed;
/* Finish this typedef and give the structure/enum its reusable type name. */
} TextOutput;


/* append()
 * Append formatted report text while counting the full required size, even when the destination is too small.
 */
/* Function signature: the types show what enters and what this function returns. */
static void append(TextOutput *out, const char *format, ...)
{                                                       /* Open this block. */
    /* Supply the next part of the surrounding declaration, call or data entry. */
    va_list args;

    /* Declare or initialize the local/shared value used by the following operations. */
    size_t remaining = out->used < out->capacity ? out->capacity - out->used : 0;

    /* Declare or initialize the local/shared value used by the following operations. */
    char *destination = remaining > 0 ? out->buffer + out->used : NULL;
    int written;                                        /* Character count reported by the formatting operation. */
    va_start(args, format);                             /* Start reading the variable arguments. */

    /* Format a variable argument list while reporting the required size. */
    written = vsnprintf(destination, remaining, format, args);
    va_end(args);                                       /* Finish reading the variable arguments. */

    /* Choose this branch according to the condition shown below. */
    if (written < 0 || out->used > (size_t)INT_MAX - (size_t)written) {
        /* Update this named field in the current structure; the right-hand side supplies the new value. */
        out->failed = 1;

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return;
    }                                                   /* Close the preceding block. */

    /* Declare or initialize the local/shared value used by the following operations. */
    out->used += (size_t)written;
}                                                       /* End append(). */


/* tle_report_format()
 * Build a report from a validated snapshot; return the required character count or an error.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_report_format(const TleReportSnapshot *snapshot, char *buffer, size_t capacity)
{                                                       /* Open this block. */
    /* Update the value or counter shown; later checks/drawing use the updated state. */
    TextOutput out = {buffer, capacity, 0, 0};

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleSuspect *accused;

    /* Declare or initialize the local/shared value used by the following operations. */
    const TleCaseContent *content;

    /* Check storage limits before reading or writing this amount. */
    if (buffer != NULL && capacity > 0) { buffer[0] = '\0'; }

    /* Check that the required context/data is present before using it. */
    if ((buffer == NULL && capacity != 0) || snapshot == NULL ||
        snapshot->case_info == NULL || snapshot->case_info->content == NULL ||
        snapshot->selected_count < TLE_MIN_ARGUMENT_LINKS ||
        snapshot->selected_count > TLE_MAX_ARGUMENT_LINKS ||
        snapshot->outcome < TLE_CORRECT_STRONG || snapshot->outcome > TLE_INCORRECT_SUSPECT) {
        /* Return this function's error/Pending code; interpret it using its own return contract. */
        return -1;
    }                                                   /* Close the preceding block. */

    /* Look up a suspect by ID; return NULL if the case or ID is unavailable. */
    accused = tle_case_suspect(snapshot->case_info, snapshot->accused_id);

    /* Check the required handle/pointer/state before taking this branch. This line also takes the shown early return. */
    if (accused == NULL) { return -1; }

    /* Update the value or counter shown; later checks/drawing use the updated state. */
    content = snapshot->case_info->content;

    /* Append formatted report text while counting the full required size, even
     * when the destination is too small. Supply the next part of the surrounding
     * declaration, call or data entry.
     */
    append(&out,"THE LAST ENTRY - CASE REPORT\r\nCase %02d - %s\r\nAccused: %s\r\nResult: %s\r\n\r\nSELECTED EVIDENCE\r\n",
           snapshot->case_info->id,snapshot->case_info->title,accused->name,
           snapshot->outcome==TLE_CORRECT_STRONG ? "Case closed" : "Case remains open");

    /* Walk the submitted findings copied into the report snapshot. */
    for (size_t i=0; i<snapshot->selected_count; ++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleEvaluatedLink *link=&snapshot->selected[i];

        /* Look up a claim and hide reveal-only claims before the reveal. */
        const TleClaimCard *claim=tle_case_claim(snapshot->case_info,link->selection.claim_id,1);

        /* Look up evidence and hide reveal-only evidence before the reveal. */
        const TleEvidenceCard *evidence=tle_case_evidence(snapshot->case_info,link->selection.evidence_id,1);

        /* Reject a computed classification outside the shared Supports..Insufficient range. */
        if (claim==NULL || evidence==NULL || link->computed<TLE_SUPPORTS || link->computed>TLE_INSUFFICIENT ||
            link->selection.interpretation<TLE_SUPPORTS || link->selection.interpretation>TLE_INSUFFICIENT) {
            /* Check storage limits before reading or writing this amount. */
            if (buffer!=NULL && capacity>0) { buffer[0]='\0'; }

            /* Return this function's error/Pending code; interpret it using its own return contract. */
            return -1;
        }                                               /* Close the preceding block. */

        /* Append formatted report text while counting the full required size,
         * even when the destination is too small. Supply the next part of the surrounding
         * declaration, call or data entry.
         */
        append(&out,"%zu. %s\r\nClaim %d: %s\r\nEvidence: %s\r\nYour interpretation: %s\r\n",
               i+1,evidence->title,claim->record.id,claim->text,evidence->text,
               tle_result_name(link->selection.interpretation));

        /* Separate the accepted ending/report path from an open case. */
        if(snapshot->outcome==TLE_CORRECT_STRONG)

            /* Append formatted report text while counting the full required
             * size, even when the destination is too small. Translate a numeric
             * classification into its readable label.
             */
            append(&out,"Evaluation: %s (%s)\r\n\r\n",tle_result_name(link->computed),
                   link->interpretation_correct==1 ? "interpreted correctly" : "interpretation needs review");
        /* Use the alternate path when the preceding condition was not selected. */
        else

            /* Append formatted report text while counting the full required size, even when the destination is too small. */
            append(&out,"Review: %s\r\n\r\n",link->interpretation_correct==1 ?
                   "Interpretation agrees with the record; relevance still needs review." :
                   "Revisit the relationship between this record and the statement.");
    }                                                   /* Close the preceding block. */

    /* Separate the accepted ending/report path from an open case. */
    if (snapshot->outcome != TLE_CORRECT_STRONG) {
        /* Append formatted report text while counting the full required size, even when the destination is too small. */
        append(&out,"CASE STILL OPEN\r\nThe submitted findings are not sufficient to close this case.\r\n"
                    "Where was each suspect during the incident? Which statements do the records support or contradict?\r\n"
                    "Does your argument account for other suspects? The full explanation is withheld until a complete argument is filed.\r\n");

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return out.failed ? -1 : (int)out.used;
    }                                                   /* Close the preceding block. */

    /* Append formatted report text while counting the full required size, even when the destination is too small. */
    append(&out,"REQUIRED ARGUMENTS\r\n");

    /* Repeat the body for the range shown, keeping its index inside the stated bound. */
    for (size_t i=0;i<content->argument_count;++i) {
        /* Declare or initialize the local/shared value used by the following operations. */
        const TleArgumentSet *argument=&content->accepted_arguments[i];

        /* Append formatted report text while counting the full required size, even when the destination is too small. */
        append(&out,"Accepted set %zu\r\n",i+1);

        /* Walk each authored finding required by this reveal or accepted argument. */
        for (size_t j=0;j<argument->required_count;++j) {
            /* Declare or initialize the local/shared value used by the following operations. */
            const TleRequiredLink *required=&argument->required_links[j];

            /* Declare or initialize the local/shared value used by the following operations. */
            int included=0;

            /* Walk the submitted findings copied into the report snapshot. */
            for (size_t k=0;k<snapshot->selected_count;++k) {
                /* Declare or initialize the local/shared value used by the following operations. */
                const TleEvaluatedLink *link=&snapshot->selected[k];

                /* Check identifiers or bounds before using the selected item. */
                if (link->selection.claim_id==required->claim_id && link->selection.evidence_id==required->evidence_id &&
                    link->selection.interpretation==required->interpretation && link->interpretation_correct==1) {
                    /* Update the value or counter shown; later checks/drawing use the updated state. */
                    included=1;
                }                                       /* Close the preceding block. */
            }                                           /* Close the preceding block. */

            /* Append formatted report text while counting the full required
             * size, even when the destination is too small. Translate a numeric
             * classification into its readable label.
             */
            append(&out,"Claim %d + evidence %d, %s: %s\r\n",required->claim_id,required->evidence_id,
                   tle_result_name(required->interpretation),included ? "Included" : "Missing or needs correction");
        }                                               /* Close the preceding block. */
    }                                                   /* Close the preceding block. */

    /* Append formatted report text while counting the full required size, even when the destination is too small. */
    append(&out,"\r\nCASE EXPLANATION\r\n%s\r\n",content->solution);

    /* Choose this branch according to the condition shown below. Supply the
     * next part of the surrounding declaration, call or data entry.
     */
    if (content->ending) append(&out,"\r\nFINAL INTERVIEW / AFTER THE DEDUCTION\r\nQuestion: %s\r\nResponse: %s\r\n",
                                content->ending->question,content->ending->response);

    /* Choose this branch according to the condition shown below. */
    if (content->epilogue) append(&out,"\r\nCASE CLOSED\r\n%s\r\n",content->epilogue);

    /* Return the computed value/object to the caller; no later line in this function runs on this path. */
    return out.failed ? -1 : (int)out.used;
}                                                       /* End tle_report_format(). */


/* error_message()
 * Copy a bounded error explanation when a buffer is supplied, then return failure.
 */
/* Function signature: the types show what enters and what this function returns. */
static int error_message(char *error,size_t capacity,const char *message)
{                                                       /* Open this block. */
    /* Check storage limits before reading or writing this amount. */
    if (error!=NULL && capacity>0) { snprintf(error,capacity,"%s",message); }

    /* Return zero according to this function's contract; zero may mean false, failure or a handled message. */
    return 0;
}                                                       /* End error_message(). */


/* tle_report_save()
 * Validate the snapshot, format it, write a temporary file and replace the destination only after a successful write/close.
 */
/* Function signature: the types show what enters and what this function returns. */
int tle_report_save(const TleGame *game,const char *path,char *error,size_t error_capacity)
{                                                       /* Open this block. */
    /* Required/current text length; allocation also needs a null terminator. */
    int length;
    /* Declare or initialize the local/shared value used by the following operations. */
    char *text;

    /* Declare or initialize the local/shared value used by the following operations. */
    char *temporary;
    /* Supply the next part of the surrounding declaration, call or data entry. */
    FILE *file;
    int write_ok;                                       /* Whether all requested report bytes were written. */
    int close_ok;                                       /* Whether closing/flushing the report stream succeeded. */
    /* Whether the completed temporary file replaced the chosen destination. */
    int replace_ok;

    /* Check storage limits before reading or writing this amount. */
    if (error!=NULL && error_capacity>0) { error[0]='\0'; }

    /* Check that the required context/data is present before using it. */
    if (game==NULL || !game->report_ready || path==NULL || path[0]=='\0') {
        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return error_message(error,error_capacity,"Submit an accusation and choose an output file first.");
    }                                                   /* Close the preceding block. */

    /* Build a report from a validated snapshot; return the required character count or an error. */
    length=tle_report_format(&game->report,NULL,0);

    /* Check storage limits before reading or writing this amount. This line also takes the shown early return. */
    if (length<0) { return error_message(error,error_capacity,"The evaluated report is invalid."); }

    text=malloc((size_t)length+1);                      /* Allocate heap memory. */

    /* Allocate heap memory. Measure a narrow string. */
    temporary=malloc(strlen(path)+MAX_PATH_BUFFER);

    /* Check the required handle/pointer/state before taking this branch. */
    if (text==NULL || temporary==NULL) {
        free(text);free(temporary);                     /* Release heap storage. */

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return error_message(error,error_capacity,"Could not allocate report memory.");
    }                                                   /* Close the preceding block. */

    /* Choose this branch according to the condition shown below. */
    if (tle_report_format(&game->report,text,(size_t)length+1)!=length) {
        free(text);free(temporary);                     /* Release heap storage. */

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return error_message(error,error_capacity,"Could not format the report.");
    }                                                   /* Close the preceding block. */
/* Compile this block only when the named platform/feature macro is defined. */
#ifdef _WIN32
    {                                                   /* Open this block. */
        /* Declare or initialize the local/shared value used by the following operations. */
        char directory[MAX_PATH];
        const char *slash=strrchr(path,'\\');           /* Find the last matching path separator. */
        const char *forward=strrchr(path,'/');          /* Find the last matching path separator. */

        /* Declare or initialize the local/shared value used by the following operations. */
        size_t directory_length;

        /* Check the required handle/pointer/state before taking this branch. */
        if (forward!=NULL && (slash==NULL || forward>slash)) { slash=forward; }

        /* Continue this comparison/logical expression; it checks values rather than assigning new ones. */
        directory_length=slash!=NULL ? (size_t)(slash-path)+1 : 0;

        /* Choose this branch according to the condition shown below. */
        if (directory_length>=sizeof(directory) || strlen(path)>=MAX_PATH) {
            free(text);free(temporary);                 /* Release heap storage. */

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return error_message(error,error_capacity,"Choose a path shorter than 260 characters.");
        }                                               /* Close the preceding block. */

        /* Choose this branch according to the condition shown below. */
        if (directory_length>0) { memcpy(directory,path,directory_length);directory[directory_length]='\0'; }

        /* Use the alternate path when the preceding condition was not selected. */
        else { strcpy(directory,"."); }

        /* Choose this branch according to the condition shown below. */
        if (!GetTempFileNameA(directory,"TLE",0,temporary)) {
            free(text);free(temporary);                 /* Release heap storage. */

            /* Return the computed value/object to the caller; no later line in this function runs on this path. */
            return error_message(error,error_capacity,"Could not create a temporary report in that folder.");
        }                                               /* Close the preceding block. */
        file=fopen(temporary,"wb");                     /* Open the file using the requested mode. */
    }                                                   /* Close the preceding block. */
#else                                                   /* Use the alternate compile-time implementation. */
    {                                                   /* Open this block. */
        /* Declare or initialize the local/shared value used by the following operations. */
        int fd;

        /* Format narrow text within its buffer limit. Measure a narrow string. */
        snprintf(temporary,strlen(path)+MAX_PATH_BUFFER,"%s.tmp.XXXXXX",path);
        fd=mkstemp(temporary);                          /* Securely create a unique host temporary file. */
        file=fd<0 ? NULL : fdopen(fd,"wb");             /* Wrap the file descriptor as a C stream. */

        /* Check the required handle/pointer/state before taking this branch. */
        if (fd>=0 && file==NULL) { close(fd); }
    }                                                   /* Close the preceding block. */
#endif                                                  /* End this compile-time branch or include guard. */
    /* Check the required handle/pointer/state before taking this branch. */
    if (file==NULL) {
        /* Remove the temporary file. Release heap storage. */
        remove(temporary);free(text);free(temporary);

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return error_message(error,error_capacity,"Could not open the temporary report.");
    }                                                   /* Close the preceding block. */

    /* Write the formatted bytes and check the full count. */
    write_ok=fwrite(text,1,(size_t)length,file)==(size_t)length;
    close_ok=fclose(file)==0;                           /* Close the file and check for a close failure. */
    free(text);                                         /* Release heap storage. */
    if (!write_ok || !close_ok) {                       /* Choose this branch according to the condition shown below. */
        remove(temporary);free(temporary);              /* Remove the temporary file. Release heap storage. */

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return error_message(error,error_capacity,"Saving failed; the previous report was preserved.");
    }                                                   /* Close the preceding block. */
/* Compile this block only when the named platform/feature macro is defined. */
#ifdef _WIN32

    /* Replace the destination using the requested Windows flags. */
    replace_ok=MoveFileExA(temporary,path,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0;
#else                                                   /* Use the alternate compile-time implementation. */
    replace_ok=rename(temporary,path)==0;               /* Replace/move the completed file on the host. */
#endif                                                  /* End this compile-time branch or include guard. */
    if (!replace_ok) {                                  /* Choose this branch according to the condition shown below. */
        remove(temporary);free(temporary);              /* Remove the temporary file. Release heap storage. */

        /* Return the computed value/object to the caller; no later line in this function runs on this path. */
        return error_message(error,error_capacity,"Could not replace the chosen report file.");
    }                                                   /* Close the preceding block. */
    free(temporary);                                    /* Release heap storage. */

    /* Return one according to this function's contract, usually a successful check or handled dialog event. */
    return 1;
}                                                       /* End tle_report_save(). */
