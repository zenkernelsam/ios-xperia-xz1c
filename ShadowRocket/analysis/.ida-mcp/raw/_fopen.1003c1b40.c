// _fopen @ 0x1003c1b40
FILE *__cdecl fopen(const char *__filename, const char *__mode)
{
  void *v4; // x8
  FILE *v5; // x20
  const char *v6; // x1

  v4 = off_100802F48;
  if ( !off_100802F48 )
  {
    v4 = dlsym((void *)0xFFFFFFFFFFFFFFFFLL, "fopen");
    off_100802F48 = v4;
    if ( !v4 )
      sub_100523468();
  }
  qword_100802F50 = 0;
  qword_100802F58 = 0;
  qword_100802F60 = 0;
  qword_100802F68 = 0;
  v5 = (FILE *)((__int64 (__fastcall *)(const char *, const char *))v4)(__filename, __mode);
  dword_100802F70 = 5;
  if ( !strcmp(__filename, "fail_read") )
  {
    qword_100802F60 = (__int64)v5;
    qword_100802F68 = (__int64)v5;
    return v5;
  }
  if ( !strncmp(__filename, "fail_write", 0xAu) )
  {
    qword_100802F58 = (__int64)v5;
    qword_100802F68 = (__int64)v5;
    v6 = "fail_write_enospc";
  }
  else
  {
    if ( strncmp(__filename, "fail_close", 0xAu) )
      return v5;
    qword_100802F50 = (__int64)v5;
    qword_100802F68 = (__int64)v5;
    v6 = "fail_close_enospc";
  }
  if ( !strcmp(__filename, v6) )
    dword_100802F70 = 28;
  return v5;
}
