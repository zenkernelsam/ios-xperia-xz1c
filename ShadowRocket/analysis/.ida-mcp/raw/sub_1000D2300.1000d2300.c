// sub_1000D2300 @ 0x1000d2300
__int64 __fastcall sub_1000D2300(__int64 a1, __int64 a2)
{
  __int64 v3; // x0
  __int64 v4; // x1
  __int64 v5; // x20
  _QWORD v7[2]; // [xsp+0h] [xbp-500h] BYREF
  _OWORD v8[4]; // [xsp+10h] [xbp-4F0h] BYREF
  _QWORD v9[2]; // [xsp+50h] [xbp-4B0h] BYREF
  _OWORD v10[4]; // [xsp+60h] [xbp-4A0h] BYREF
  _QWORD v11[2]; // [xsp+A0h] [xbp-460h] BYREF
  _OWORD v12[5]; // [xsp+B0h] [xbp-450h] BYREF
  _OWORD v13[4]; // [xsp+100h] [xbp-400h] BYREF
  _OWORD v14[9]; // [xsp+140h] [xbp-3C0h] BYREF
  _OWORD v15[8]; // [xsp+1D0h] [xbp-330h] BYREF
  _OWORD v16[3]; // [xsp+250h] [xbp-2B0h] BYREF
  _OWORD v17[6]; // [xsp+280h] [xbp-280h] BYREF
  _OWORD v18[6]; // [xsp+2E0h] [xbp-220h] BYREF
  _OWORD v19[6]; // [xsp+340h] [xbp-1C0h] BYREF
  _OWORD v20[6]; // [xsp+3A0h] [xbp-160h] BYREF
  _OWORD v21[8]; // [xsp+400h] [xbp-100h] BYREF
  _OWORD v22[3]; // [xsp+480h] [xbp-80h] BYREF

  v7[0] = 0;
  v7[1] = 0;
  v3 = nullsub_7(a1, a2);
  nullsub_7(v3, v4);
  v22[0] = *(_OWORD *)&off_10071AF48;
  v22[1] = *(_OWORD *)&off_10071AF58;
  v22[2] = xmmword_10071AF68;
  v21[4] = *(_OWORD *)&off_10071AFB8;
  v21[5] = *(_OWORD *)&off_10071AFC8;
  v21[6] = *(_OWORD *)&off_10071AFD8;
  v21[7] = xmmword_10071AFE8;
  v21[0] = *(_OWORD *)&off_10071AF78;
  v21[1] = *(_OWORD *)&off_10071AF88;
  v21[2] = *(_OWORD *)&off_10071AF98;
  v21[3] = *(_OWORD *)&off_10071AFA8;
  v20[2] = *(_OWORD *)&off_10071B018;
  v20[3] = *(_OWORD *)&off_10071B028;
  v20[4] = *(_OWORD *)&off_10071B038;
  v20[5] = xmmword_10071B048;
  v20[0] = *(_OWORD *)&off_10071AFF8;
  v20[1] = *(_OWORD *)&off_10071B008;
  v19[2] = *(_OWORD *)&off_10071B078;
  v19[3] = *(_OWORD *)&off_10071B088;
  v19[4] = *(_OWORD *)&off_10071B098;
  v19[5] = xmmword_10071B0A8;
  v19[0] = *(_OWORD *)&off_10071B058;
  v19[1] = *(_OWORD *)&off_10071B068;
  v18[2] = *(_OWORD *)&off_10071B0D8;
  v18[3] = *(_OWORD *)&off_10071B0E8;
  v18[4] = *(_OWORD *)&off_10071B0F8;
  v18[5] = xmmword_10071B108;
  v18[0] = *(_OWORD *)&off_10071B0B8;
  v18[1] = *(_OWORD *)&off_10071B0C8;
  v17[2] = *(_OWORD *)&off_10071B138;
  v17[3] = *(_OWORD *)&off_10071B148;
  v17[4] = *(_OWORD *)&off_10071B158;
  v17[5] = xmmword_10071B168;
  v17[0] = *(_OWORD *)&off_10071B118;
  v17[1] = *(_OWORD *)&off_10071B128;
  v16[0] = *(_OWORD *)&off_10071B178;
  v16[1] = *(_OWORD *)&off_10071B188;
  v16[2] = xmmword_10071B198;
  v15[4] = *(_OWORD *)&off_10071B1E8;
  v15[5] = *(_OWORD *)&off_10071B1F8;
  v15[6] = *(_OWORD *)&off_10071B208;
  v15[7] = xmmword_10071B218;
  v15[0] = *(_OWORD *)&off_10071B1A8;
  v15[1] = *(_OWORD *)&off_10071B1B8;
  v15[2] = *(_OWORD *)&off_10071B1C8;
  v15[3] = *(_OWORD *)&off_10071B1D8;
  v14[6] = *(_OWORD *)&off_10071B288;
  v14[7] = *(_OWORD *)&off_10071B298;
  v14[8] = xmmword_10071B2A8;
  v14[2] = *(_OWORD *)&off_10071B248;
  v14[3] = *(_OWORD *)&off_10071B258;
  v14[4] = *(_OWORD *)&off_10071B268;
  v14[5] = *(_OWORD *)&off_10071B278;
  v14[0] = *(_OWORD *)&off_10071B228;
  v14[1] = *(_OWORD *)&off_10071B238;
  v13[0] = *(_OWORD *)&off_10071B2B8;
  v13[1] = *(_OWORD *)&off_10071B2C8;
  v13[2] = *(_OWORD *)&off_10071B2D8;
  v13[3] = xmmword_10071B2E8;
  v12[2] = *(_OWORD *)&off_10071B318;
  v12[3] = *(_OWORD *)&off_10071B328;
  v12[4] = xmmword_10071B338;
  v12[0] = *(_OWORD *)&off_10071B2F8;
  v12[1] = *(_OWORD *)&off_10071B308;
  v11[0] = 0;
  v11[1] = 0;
  v10[0] = *(_OWORD *)&off_10071B348;
  v10[1] = *(_OWORD *)&off_10071B358;
  v10[2] = *(_OWORD *)&off_10071B368;
  v10[3] = xmmword_10071B378;
  v9[0] = 0;
  v9[1] = 0;
  v8[0] = *(_OWORD *)&off_10071B388;
  v8[1] = *(_OWORD *)&off_10071B398;
  v8[2] = *(_OWORD *)&off_10071B3A8;
  v8[3] = xmmword_10071B3B8;
  lua_createtable(a1, 0, 0);
  luaL_setfuncs(a1, v22, 0);
  v5 = lua_gettop(a1);
  sub_1000D451C(a1, "digest", sub_1000D45C8, sub_1000D4658);
  sub_1000D451C(a1, "encrypt", sub_1000D480C, sub_1000D49B8);
  sub_1000D451C(a1, "decrypt", sub_1000D4BE0, sub_1000D4D8C);
  sub_1000D451C(a1, "verify", sub_1000D4F9C, sub_1000D5060);
  sub_1000D451C(a1, "sign", sub_1000D51A0, sub_1000D5264);
  sub_1000D451C(a1, "x509_cert", sub_1000D5394, sub_1000D53E4);
  sub_1000D451C(a1, "x509_ca", sub_1000D53FC, sub_1000D545C);
  if ( (_DWORD)v5 != (unsigned int)lua_gettop(a1) )
    sub_100521374();
  sub_1000D2198(a1, "crypto.digest", v21);
  sub_1000D2198(a1, "crypto.encrypt", v20);
  sub_1000D2198(a1, "crypto.decrypt", v19);
  sub_1000D2198(a1, "crypto.hmac", v15);
  sub_1000D2198(a1, "crypto.sign", v18);
  sub_1000D2198(a1, "crypto.verify", v17);
  sub_1000D2198(a1, "crypto.pkey", v12);
  sub_1000D2198(a1, "crypto.x509", v10);
  sub_1000D2198(a1, "crypto.x509_ca", v8);
  lua_settop(a1, v5);
  sub_1000D5474(a1, "crypto.rand", v14);
  sub_1000D5474(a1, "crypto.hmac", v16);
  sub_1000D5474(a1, "crypto.pkey", v13);
  sub_1000D5474(a1, "crypto.x509", v11);
  sub_1000D5474(a1, "crypto.x509_ca", v9);
  if ( (_DWORD)v5 != (unsigned int)lua_gettop(a1) )
    sub_10052139C();
  luaL_setfuncs(a1, v7, 0);
  sub_1000D2268(a1);
  return 1;
}
