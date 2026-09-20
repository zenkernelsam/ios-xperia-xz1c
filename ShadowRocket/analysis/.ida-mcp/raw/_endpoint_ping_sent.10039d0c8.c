// _endpoint_ping_sent @ 0x10039d0c8
__int64 __fastcall endpoint_ping_sent(__int64 result, __int64 a2)
{
  if ( result )
    *(_QWORD *)(result + 80) = a2;
  return result;
}
