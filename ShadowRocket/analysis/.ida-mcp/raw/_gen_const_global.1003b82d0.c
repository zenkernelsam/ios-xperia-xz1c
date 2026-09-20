// _gen_const_global @ 0x1003b82d0
__int64 __fastcall gen_const_global(__int64 a1, __int64 a2, const char *a3)
{
  __int64 v6; // x22

  if ( (~*((_DWORD *)opcode_describe(9u) + 4) & 0x406) != 0 )
    sub_1005225B8();
  v6 = jv_mem_alloc(160);
  *(_QWORD *)v6 = 0;
  *(_QWORD *)(v6 + 8) = 0;
  *(_DWORD *)(v6 + 16) = 9;
  *(_DWORD *)(v6 + 152) = -1;
  *(_QWORD *)(v6 + 88) = 0;
  *(_QWORD *)(v6 + 96) = 0;
  *(_QWORD *)(v6 + 104) = -1;
  *(_OWORD *)(v6 + 112) = 0u;
  *(_OWORD *)(v6 + 128) = 0u;
  *(_QWORD *)(v6 + 72) = -1;
  *(_QWORD *)(v6 + 80) = 0;
  *(_QWORD *)(v6 + 64) = 0;
  *(_QWORD *)(v6 + 40) = a1;
  *(_QWORD *)(v6 + 48) = a2;
  *(_QWORD *)(v6 + 88) = strdup(a3);
  *(_DWORD *)(v6 + 96) = 0;
  return v6;
}
