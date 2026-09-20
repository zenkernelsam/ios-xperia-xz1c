// _ssh_chacha_keysetup @ 0x1003fd760
int8x8_t __fastcall ssh_chacha_keysetup(__int64 a1, _DWORD *a2, int a3)
{
  _DWORD *v3; // x9
  int8x8_t result; // d0

  *(_DWORD *)(a1 + 16) = *a2;
  *(_DWORD *)(a1 + 20) = a2[1];
  *(_DWORD *)(a1 + 24) = a2[2];
  *(_DWORD *)(a1 + 28) = a2[3];
  v3 = &a2[4 * (a3 == 256)];
  *(_DWORD *)(a1 + 32) = *v3;
  *(_DWORD *)(a1 + 36) = v3[1];
  *(_DWORD *)(a1 + 40) = v3[2];
  *(_DWORD *)(a1 + 44) = v3[3];
  *(_DWORD *)a1 = 1634760805;
  result = vbsl_s8(
             (int8x8_t)vcltz_s32(vshl_n_s32(vdup_n_s32(a3 == 256), 0x1Fu)),
             (int8x8_t)0x79622D323320646ELL,
             (int8x8_t)0x79622D363120646ELL);
  *(int8x8_t *)(a1 + 4) = result;
  *(_DWORD *)(a1 + 12) = 1797285236;
  return result;
}
