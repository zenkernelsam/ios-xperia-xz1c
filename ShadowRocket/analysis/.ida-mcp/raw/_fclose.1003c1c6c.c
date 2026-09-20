// _fclose @ 0x1003c1c6c
int __cdecl fclose(FILE *a1)
{
  void *v2; // x8
  int result; // w0

  v2 = off_100802F78;
  if ( !off_100802F78 )
  {
    v2 = dlsym((void *)0xFFFFFFFFFFFFFFFFLL, "fclose");
    off_100802F78 = v2;
    if ( !v2 )
      sub_100523490();
  }
  result = ((__int64 (__fastcall *)(FILE *))v2)(a1);
  if ( (FILE *)qword_100802F50 == a1 )
  {
    qword_100802F50 = 0;
    qword_100802F58 = 0;
    qword_100802F60 = 0;
    qword_100802F68 = 0;
    return -1;
  }
  return result;
}
