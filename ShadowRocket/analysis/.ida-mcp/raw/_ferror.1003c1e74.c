// _ferror @ 0x1003c1e74
int __cdecl ferror(FILE *a1)
{
  void *v2; // x8
  int result; // w0
  int v4; // w19

  v2 = off_100802F98;
  if ( !off_100802F98 )
  {
    v2 = dlsym((void *)0xFFFFFFFFFFFFFFFFLL, "ferror");
    off_100802F98 = v2;
    if ( !v2 )
      sub_100523530();
  }
  result = ((__int64 (__fastcall *)(FILE *))v2)(a1);
  if ( (FILE *)qword_100802F68 == a1 )
  {
    v4 = dword_100802F70;
    *__error() = v4;
    return 1;
  }
  return result;
}
