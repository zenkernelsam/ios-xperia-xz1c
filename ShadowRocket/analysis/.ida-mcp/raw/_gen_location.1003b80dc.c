// _gen_location @ 0x1003b80dc
__int64 *__fastcall gen_location(__int64 a1, __int64 a2, __int64 *a3)
{
  __int64 *v6; // x23

  if ( a3 )
  {
    v6 = a3;
    do
    {
      if ( *((_DWORD *)v6 + 18) == -1 && *((_DWORD *)v6 + 19) == -1 )
      {
        v6[9] = a1;
        v6[8] = locfile_retain(a2);
      }
      v6 = (__int64 *)*v6;
    }
    while ( v6 );
  }
  return a3;
}
