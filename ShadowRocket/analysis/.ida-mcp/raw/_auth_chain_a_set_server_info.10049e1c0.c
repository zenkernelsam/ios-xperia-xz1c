// _auth_chain_a_set_server_info @ 0x10049e1c0
__n128 __fastcall auth_chain_a_set_server_info(__int64 a1, __int64 a2)
{
  __n128 result; // q0
  __int128 v3; // q1
  __int128 v4; // q2

  *(_OWORD *)a1 = *(_OWORD *)a2;
  result = *(__n128 *)(a2 + 16);
  v3 = *(_OWORD *)(a2 + 32);
  v4 = *(_OWORD *)(a2 + 48);
  *(_QWORD *)(a1 + 64) = *(_QWORD *)(a2 + 64);
  *(_OWORD *)(a1 + 32) = v3;
  *(_OWORD *)(a1 + 48) = v4;
  *(__n128 *)(a1 + 16) = result;
  return result;
}
