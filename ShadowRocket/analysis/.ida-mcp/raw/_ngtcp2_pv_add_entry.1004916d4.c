// _ngtcp2_pv_add_entry @ 0x1004916d4
__int64 __fastcall ngtcp2_pv_add_entry(__int64 a1, __int64 *a2, __int64 a3, char a4, __int64 a5)
{
  __int64 result; // x0
  __int64 v10; // x8

  if ( !*(_QWORD *)(a1 + 688) )
    sub_10052B610();
  if ( !*(_QWORD *)(a1 + 456) )
    *(_QWORD *)(a1 + 672) = a5;
  result = ngtcp2_ringbuf_push_back(a1 + 416);
  v10 = *a2;
  *(_QWORD *)result = a3;
  *(_BYTE *)(result + 8) = a4;
  *(_QWORD *)(result + 9) = v10;
  *(_BYTE *)(a1 + 696) &= ~2u;
  --*(_QWORD *)(a1 + 688);
  return result;
}
