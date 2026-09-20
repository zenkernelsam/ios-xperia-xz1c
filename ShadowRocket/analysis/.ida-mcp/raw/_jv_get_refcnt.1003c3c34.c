// _jv_get_refcnt @ 0x1003c3c34
__int64 __fastcall jv_get_refcnt(char a1, unsigned int *a2)
{
  if ( a1 < 0 )
    return *a2;
  else
    return 1;
}
