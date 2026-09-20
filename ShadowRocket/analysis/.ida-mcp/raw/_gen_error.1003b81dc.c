// _gen_error @ 0x1003b81dc
double __fastcall gen_error(__int64 a1, __int64 a2)
{
  __int64 v4; // x0

  if ( (opcode_describe(0x2Au)[16] & 2) == 0 )
    sub_100522568();
  v4 = jv_mem_alloc(160);
  *(_QWORD *)v4 = 0;
  *(_QWORD *)(v4 + 8) = 0;
  *(_DWORD *)(v4 + 16) = 42;
  *(_DWORD *)(v4 + 152) = -1;
  *(_QWORD *)(v4 + 88) = 0;
  *(_QWORD *)(v4 + 96) = 0;
  *(_QWORD *)(v4 + 104) = -1;
  *(_OWORD *)(v4 + 112) = 0u;
  *(_OWORD *)(v4 + 128) = 0u;
  *(_QWORD *)(v4 + 72) = -1;
  *(_QWORD *)(v4 + 80) = 0;
  *(_QWORD *)(v4 + 64) = 0;
  *(_QWORD *)(v4 + 40) = a1;
  *(_QWORD *)(v4 + 48) = a2;
  return 0.0;
}
