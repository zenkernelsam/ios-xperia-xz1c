// _keypair_update @ 0x1003a9ed4
__int128 *__fastcall keypair_update(__int64 a1, __int128 *a2)
{
  __int128 *result; // x0
  __int128 v4; // q0
  __int128 v5; // q2
  __int128 v6; // q1
  __int128 v7; // q3
  __int128 v8; // q1
  __int128 v9; // q2
  __int128 v10; // q2
  __int128 v11; // q3

  result = (__int128 *)(a1 + 408);
  if ( result == a2 )
  {
    v4 = *(_OWORD *)(a1 + 200);
    v5 = *(_OWORD *)(a1 + 232);
    *(_OWORD *)(a1 + 360) = *(_OWORD *)(a1 + 216);
    *(_OWORD *)(a1 + 376) = v5;
    *(_OWORD *)(a1 + 392) = *(_OWORD *)(a1 + 248);
    v6 = *(_OWORD *)(a1 + 136);
    v7 = *(_OWORD *)(a1 + 168);
    *(_OWORD *)(a1 + 296) = *(_OWORD *)(a1 + 152);
    *(_OWORD *)(a1 + 312) = v7;
    *(_OWORD *)(a1 + 328) = *(_OWORD *)(a1 + 184);
    *(_OWORD *)(a1 + 344) = v4;
    *(_OWORD *)(a1 + 264) = *(_OWORD *)(a1 + 120);
    *(_OWORD *)(a1 + 280) = v6;
    v8 = result[4];
    *(_OWORD *)(a1 + 200) = result[5];
    v9 = result[7];
    *(_OWORD *)(a1 + 216) = result[6];
    *(_OWORD *)(a1 + 232) = v9;
    *(_OWORD *)(a1 + 248) = result[8];
    v10 = *result;
    *(_OWORD *)(a1 + 136) = result[1];
    v11 = result[3];
    *(_OWORD *)(a1 + 152) = result[2];
    *(_OWORD *)(a1 + 168) = v11;
    *(_OWORD *)(a1 + 184) = v8;
    *(_OWORD *)(a1 + 120) = v10;
    result = (__int128 *)sub_1002DC078(result, 144);
    *(_BYTE *)(a1 + 408) = 0;
  }
  return result;
}
