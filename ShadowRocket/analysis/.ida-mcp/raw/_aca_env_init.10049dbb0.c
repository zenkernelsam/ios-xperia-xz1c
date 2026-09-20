// _aca_env_init @ 0x10049dbb0
__int64 __fastcall aca_env_init(__int64 a1, const char *a2)
{
  __int64 v4; // x21
  __int64 v5; // x22
  int v6; // w0
  __int64 result; // x0

  *(_OWORD *)(a1 + 48) = 0u;
  *(_OWORD *)(a1 + 64) = 0u;
  *(_OWORD *)(a1 + 16) = 0u;
  *(_OWORD *)(a1 + 32) = 0u;
  *(_OWORD *)a1 = 0u;
  v4 = sub_1002AF494();
  *(_QWORD *)a1 = v4;
  v5 = sub_1002C4104();
  v6 = strlen(a2);
  result = sub_1002AC288(v4, v5, 0, a2, v6, 1, a1 + 10, 0);
  *(_WORD *)(a1 + 8) = result;
  return result;
}
