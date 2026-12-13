#ifndef _TOOLS_VCGENCMD_
#define _TOOLS_VCGENCMD_

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

#define MAX_STRING (4*1024)

int mbox_open();
void mbox_close(int file_desc);
unsigned gencmd(int file_desc, const char *command, char *result, int result_len);


#ifdef __cplusplus
}
#endif // __cplusplus

#endif // _TOOLS_VCGENCMD_
