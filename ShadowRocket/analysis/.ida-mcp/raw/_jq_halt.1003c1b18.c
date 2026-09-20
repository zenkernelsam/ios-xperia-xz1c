// _jq_halt @ 0x1003c1b18
__int64 __fastcall jq_halt(__int64 result, __int64 a2, __int64 a3, __int64 a4, __int64 a5)
{
  if ( *(_DWORD *)(result + 136) )
    sub_100523440(result, a2);
  *(_DWORD *)(result + 136) = 1;
  *(_QWORD *)(result + 144) = a2;
  *(_QWORD *)(result + 152) = a3;
  *(_QWORD *)(result + 160) = a4;
  *(_QWORD *)(result + 168) = a5;
  return result;
}
