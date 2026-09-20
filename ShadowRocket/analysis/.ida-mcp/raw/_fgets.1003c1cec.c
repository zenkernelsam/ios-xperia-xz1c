// _fgets @ 0x1003c1cec
// local variable allocation has failed, the output may be wrong!
char *__cdecl fgets(char *a1, int a2, FILE *a3)
{
  __int64 v4; // x20
  void *v6; // x8
  char *result; // x0

  v4 = *(_QWORD *)&a2;
  v6 = off_100802F80;
  if ( !off_100802F80 )
  {
    v6 = dlsym((void *)0xFFFFFFFFFFFFFFFFLL, "fgets");
    off_100802F80 = v6;
    if ( !v6 )
      sub_1005234B8();
  }
  result = (char *)((__int64 (__fastcall *)(char *, __int64, FILE *))v6)(a1, v4, a3);
  if ( (FILE *)qword_100802F60 == a3 )
    return 0;
  return result;
}
