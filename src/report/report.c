#define _POSIX_C_SOURCE 200809L
#include "report.h"
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_PATH_BUFFER 280
#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

typedef struct {
    char *buffer;
    size_t capacity;
    size_t used;
    int failed;
} TextOutput;

static void append(TextOutput *out, const char *format, ...)
{
    va_list args;
    size_t remaining = out->used < out->capacity ? out->capacity - out->used : 0;
    char *destination = remaining > 0 ? out->buffer + out->used : NULL;
    int written;
    va_start(args, format);
    written = vsnprintf(destination, remaining, format, args);
    va_end(args);
    if (written < 0 || out->used > (size_t)INT_MAX - (size_t)written) {
        out->failed = 1;
        return;
    }
    out->used += (size_t)written;
}

int tle_report_format(const TleReportSnapshot *snapshot, char *buffer, size_t capacity)
{
    TextOutput out = {buffer, capacity, 0, 0};
    const TleSuspect *accused;
    const TleCaseContent *content;
    if (buffer != NULL && capacity > 0) { buffer[0] = '\0'; }
    if ((buffer == NULL && capacity != 0) || snapshot == NULL ||
        snapshot->case_info == NULL || snapshot->case_info->content == NULL ||
        snapshot->selected_count < TLE_MIN_ARGUMENT_LINKS ||
        snapshot->selected_count > TLE_MAX_ARGUMENT_LINKS ||
        snapshot->outcome < TLE_CORRECT_STRONG || snapshot->outcome > TLE_INCORRECT_SUSPECT) {
        return -1;
    }
    accused = tle_case_suspect(snapshot->case_info, snapshot->accused_id);
    if (accused == NULL) { return -1; }
    content = snapshot->case_info->content;
    append(&out,"THE LAST ENTRY - CASE REPORT\r\nCase %02d - %s\r\nAccused: %s\r\nResult: %s\r\n\r\nSELECTED EVIDENCE\r\n",
           snapshot->case_info->id,snapshot->case_info->title,accused->name,
           snapshot->outcome==TLE_CORRECT_STRONG ? "Case closed" : "Case remains open");
    for (size_t i=0; i<snapshot->selected_count; ++i) {
        const TleEvaluatedLink *link=&snapshot->selected[i];
        const TleClaimCard *claim=tle_case_claim(snapshot->case_info,link->selection.claim_id,1);
        const TleEvidenceCard *evidence=tle_case_evidence(snapshot->case_info,link->selection.evidence_id,1);
        if (claim==NULL || evidence==NULL || link->computed<TLE_SUPPORTS || link->computed>TLE_INSUFFICIENT ||
            link->selection.interpretation<TLE_SUPPORTS || link->selection.interpretation>TLE_INSUFFICIENT) {
            if (buffer!=NULL && capacity>0) { buffer[0]='\0'; }
            return -1;
        }
        append(&out,"%zu. %s\r\nClaim %d: %s\r\nEvidence: %s\r\nYour interpretation: %s\r\n",
               i+1,evidence->title,claim->record.id,claim->text,evidence->text,
               tle_result_name(link->selection.interpretation));
        if(snapshot->outcome==TLE_CORRECT_STRONG)
            append(&out,"Evaluation: %s (%s)\r\n\r\n",tle_result_name(link->computed),
                   link->interpretation_correct==1 ? "interpreted correctly" : "interpretation needs review");
        else
            append(&out,"Review: %s\r\n\r\n",link->interpretation_correct==1 ?
                   "Interpretation agrees with the record; relevance still needs review." :
                   "Revisit the relationship between this record and the statement.");
    }
    if (snapshot->outcome != TLE_CORRECT_STRONG) {
        append(&out,"CASE STILL OPEN\r\nThe submitted findings are not sufficient to close this case.\r\n"
                    "Where was each suspect during the incident? Which statements do the records support or contradict?\r\n"
                    "Does your argument account for other suspects? The full explanation is withheld until a complete argument is filed.\r\n");
        return out.failed ? -1 : (int)out.used;
    }
    append(&out,"REQUIRED ARGUMENTS\r\n");
    for (size_t i=0;i<content->argument_count;++i) {
        const TleArgumentSet *argument=&content->accepted_arguments[i];
        append(&out,"Accepted set %zu\r\n",i+1);
        for (size_t j=0;j<argument->required_count;++j) {
            const TleRequiredLink *required=&argument->required_links[j];
            int included=0;
            for (size_t k=0;k<snapshot->selected_count;++k) {
                const TleEvaluatedLink *link=&snapshot->selected[k];
                if (link->selection.claim_id==required->claim_id && link->selection.evidence_id==required->evidence_id &&
                    link->selection.interpretation==required->interpretation && link->interpretation_correct==1) {
                    included=1;
                }
            }
            append(&out,"Claim %d + evidence %d, %s: %s\r\n",required->claim_id,required->evidence_id,
                   tle_result_name(required->interpretation),included ? "Included" : "Missing or needs correction");
        }
    }
    append(&out,"\r\nCASE EXPLANATION\r\n%s\r\n",content->solution);
    if (content->ending) append(&out,"\r\nFINAL INTERVIEW / AFTER THE DEDUCTION\r\nQuestion: %s\r\nResponse: %s\r\n",
                                content->ending->question,content->ending->response);
    if (content->epilogue) append(&out,"\r\nCASE CLOSED\r\n%s\r\n",content->epilogue);
    return out.failed ? -1 : (int)out.used;
}

static int error_message(char *error,size_t capacity,const char *message)
{
    if (error!=NULL && capacity>0) { snprintf(error,capacity,"%s",message); }
    return 0;
}

int tle_report_save(const TleGame *game,const char *path,char *error,size_t error_capacity)
{
    int length;
    char *text;
    char *temporary;
    FILE *file;
    int write_ok;
    int close_ok;
    int replace_ok;
    if (error!=NULL && error_capacity>0) { error[0]='\0'; }
    if (game==NULL || !game->report_ready || path==NULL || path[0]=='\0') {
        return error_message(error,error_capacity,"Submit an accusation and choose an output file first.");
    }
    length=tle_report_format(&game->report,NULL,0);
    if (length<0) { return error_message(error,error_capacity,"The evaluated report is invalid."); }
    text=malloc((size_t)length+1);
    temporary=malloc(strlen(path)+MAX_PATH_BUFFER);
    if (text==NULL || temporary==NULL) {
        free(text);free(temporary);
        return error_message(error,error_capacity,"Could not allocate report memory.");
    }
    if (tle_report_format(&game->report,text,(size_t)length+1)!=length) {
        free(text);free(temporary);
        return error_message(error,error_capacity,"Could not format the report.");
    }
#ifdef _WIN32
    {
        char directory[MAX_PATH];
        const char *slash=strrchr(path,'\\');
        const char *forward=strrchr(path,'/');
        size_t directory_length;
        if (forward!=NULL && (slash==NULL || forward>slash)) { slash=forward; }
        directory_length=slash!=NULL ? (size_t)(slash-path)+1 : 0;
        if (directory_length>=sizeof(directory) || strlen(path)>=MAX_PATH) {
            free(text);free(temporary);
            return error_message(error,error_capacity,"Choose a path shorter than 260 characters.");
        }
        if (directory_length>0) { memcpy(directory,path,directory_length);directory[directory_length]='\0'; }
        else { strcpy(directory,"."); }
        if (!GetTempFileNameA(directory,"TLE",0,temporary)) {
            free(text);free(temporary);
            return error_message(error,error_capacity,"Could not create a temporary report in that folder.");
        }
        file=fopen(temporary,"wb");
    }
#else
    {
        int fd;
        snprintf(temporary,strlen(path)+MAX_PATH_BUFFER,"%s.tmp.XXXXXX",path);
        fd=mkstemp(temporary);
        file=fd<0 ? NULL : fdopen(fd,"wb");
        if (fd>=0 && file==NULL) { close(fd); }
    }
#endif
    if (file==NULL) {
        remove(temporary);free(text);free(temporary);
        return error_message(error,error_capacity,"Could not open the temporary report.");
    }
    write_ok=fwrite(text,1,(size_t)length,file)==(size_t)length;
    close_ok=fclose(file)==0;
    free(text);
    if (!write_ok || !close_ok) {
        remove(temporary);free(temporary);
        return error_message(error,error_capacity,"Saving failed; the previous report was preserved.");
    }
#ifdef _WIN32
    replace_ok=MoveFileExA(temporary,path,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0;
#else
    replace_ok=rename(temporary,path)==0;
#endif
    if (!replace_ok) {
        remove(temporary);free(temporary);
        return error_message(error,error_capacity,"Could not replace the chosen report file.");
    }
    free(temporary);
    return 1;
}
