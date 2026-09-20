// sub_10010E994 @ 0x10010e994
unsigned __int8 *__fastcall sub_10010E994(__int64 a1)
{
  __int64 v2; // x8
  __int64 v3; // x1

  v2 = *(_QWORD *)(a1 + 16);
  if ( *(_DWORD *)(v2 + 100) == 2 )
  {
    sub_1002676E0(*(_QWORD *)(a1 + 8), 0, 0, a1 + 173, 0xFFFFFFFFLL);
    v2 = *(_QWORD *)(a1 + 16);
  }
  if ( *(_DWORD *)(v2 + 104) == 8 )
    v3 = 8;
  else
    v3 = (int)sub_1000EACE8(*(unsigned __int8 *)(v2 + 112));
  return sodium_increment((unsigned __int8 *)(a1 + 173), v3);
}
