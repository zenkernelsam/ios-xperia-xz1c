// _shake_xof @ 0x1004c0354
_QWORD *__fastcall shake_xof(__int64 a1)
{
  _QWORD *result; // x0

  *(_BYTE *)(a1 + *(int *)(a1 + 200)) ^= 0x1Fu;
  *(_BYTE *)(*(int *)(a1 + 204) + a1 - 1) ^= 0x80u;
  result = sha3_keccakf((_QWORD *)a1);
  *(_DWORD *)(a1 + 200) = 0;
  return result;
}
