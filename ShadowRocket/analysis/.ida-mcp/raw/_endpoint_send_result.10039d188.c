// _endpoint_send_result @ 0x10039d188
__int64 __fastcall endpoint_send_result(__int64 result, int a2, __int64 a3)
{
  unsigned int v3; // w8
  unsigned __int64 v4; // x8

  if ( result )
  {
    if ( a2 )
    {
      ++*(_WORD *)(result + 102);
      *(_QWORD *)(result + 104) = 0;
      if ( *(_WORD *)(result + 100) )
        --*(_WORD *)(result + 100);
    }
    else
    {
      v3 = *(unsigned __int16 *)(result + 100);
      if ( v3 == 0xFFFF )
        v3 = 65534;
      else
        *(_WORD *)(result + 100) = v3 + 1;
      if ( (unsigned int)(*(_DWORD *)result - 1) <= 1 )
      {
        if ( v3 >= 4 )
          LOBYTE(v3) = 4;
        v4 = 5000000000LL << v3;
        if ( v4 >= 0xDF8475800LL )
          v4 = 60000000000LL;
        *(_QWORD *)(result + 104) = v4 + a3;
      }
    }
  }
  return result;
}
