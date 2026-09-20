// _clearerr @ 0x1003c1ee8
void __cdecl clearerr(FILE *a1)
{
  void *v2; // x8

  v2 = off_100802FA0;
  if ( !off_100802FA0 )
  {
    v2 = dlsym((void *)0xFFFFFFFFFFFFFFFFLL, "clearerr");
    off_100802FA0 = v2;
    if ( !v2 )
      sub_100523558();
  }
  ((void (__fastcall *)(FILE *))v2)(a1);
  if ( (FILE *)qword_100802F68 == a1 )
  {
    qword_100802F50 = 0;
    qword_100802F58 = 0;
    qword_100802F60 = 0;
    qword_100802F68 = 0;
    dword_100802F70 = 0;
  }
}
