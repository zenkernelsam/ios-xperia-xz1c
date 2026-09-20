// _gen_op_unbound @ 0x1003b85c8
__int64 __fastcall gen_op_unbound(unsigned int a1, const char *a2)
{
  __int64 v4; // x21

  if ( (opcode_describe(a1)[17] & 4) == 0 )
    sub_100522748();
  v4 = jv_mem_alloc(160);
  *(_QWORD *)v4 = 0;
  *(_QWORD *)(v4 + 8) = 0;
  *(_DWORD *)(v4 + 16) = a1;
  *(_DWORD *)(v4 + 152) = -1;
  *(_QWORD *)(v4 + 88) = 0;
  *(_QWORD *)(v4 + 96) = 0;
  *(_QWORD *)(v4 + 104) = -1;
  *(_OWORD *)(v4 + 112) = 0u;
  *(_OWORD *)(v4 + 128) = 0u;
  *(_QWORD *)(v4 + 72) = -1;
  *(_QWORD *)(v4 + 80) = 0;
  *(_QWORD *)(v4 + 64) = 0;
  *(_QWORD *)(v4 + 88) = strdup(a2);
  *(_DWORD *)(v4 + 96) = 1;
  return v4;
}
