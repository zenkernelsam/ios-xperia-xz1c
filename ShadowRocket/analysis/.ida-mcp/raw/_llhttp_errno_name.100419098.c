// _llhttp_errno_name @ 0x100419098
char *__fastcall llhttp_errno_name(unsigned int a1)
{
  if ( a1 >= 0x27 || ((0x4FFFFFFFFFuLL >> a1) & 1) == 0 )
    abort();
  return off_1007316D8[a1];
}
