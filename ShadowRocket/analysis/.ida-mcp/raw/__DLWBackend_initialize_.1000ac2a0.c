// +[DLWBackend initialize] @ 0x1000ac2a0 size=0x404
void __cdecl +[DLWBackend initialize](id a1, SEL a2)
{
  NSDictionary *v2; // x0
  void *v3; // x8
  _QWORD v4[28]; // [xsp+8h] [xbp-1D8h] BYREF
  _QWORD v5[28]; // [xsp+E8h] [xbp-F8h] BYREF

  if ( (id)objc_opt_class(&OBJC_CLASS___DLWBackend) == a1 )
  {
    v4[0] = CFSTR("Shadowsocks");
    v5[0] = objc_opt_class(&OBJC_CLASS___DLWSSBackend);
    v4[1] = CFSTR("ShadowsocksR");
    v5[1] = objc_opt_class(&OBJC_CLASS___DLWSSRBackend);
    v4[2] = CFSTR("Vmess");
    v5[2] = objc_opt_class(&OBJC_CLASS___DLWVmessBackend);
    v4[3] = CFSTR("VLESS");
    v5[3] = objc_opt_class(&OBJC_CLASS___DLWVmessBackend);
    v4[4] = CFSTR("HTTP");
    v5[4] = objc_opt_class(&OBJC_CLASS___DLWHTTPBackend);
    v4[5] = CFSTR("HTTPS");
    v5[5] = objc_opt_class(&OBJC_CLASS___DLWHTTPBackend);
    v4[6] = CFSTR("HTTP2");
    v5[6] = objc_opt_class(&OBJC_CLASS___DLWHTTP2Backend);
    v4[7] = CFSTR("HTTP3");
    v5[7] = objc_opt_class(&OBJC_CLASS___DLWHTTP2Backend);
    v4[8] = CFSTR("Socks5");
    v5[8] = objc_opt_class(&OBJC_CLASS___DLWSocksBackend);
    v4[9] = CFSTR("SSocks5");
    v5[9] = objc_opt_class(&OBJC_CLASS___DLWSocksBackend);
    v4[10] = CFSTR("Trojan");
    v5[10] = objc_opt_class(&OBJC_CLASS___DLWTrojanBackend);
    v4[11] = CFSTR("GFW.Press");
    v5[11] = objc_opt_class(&OBJC_CLASS___DLWGFWPressBackend);
    v4[12] = CFSTR("Lua");
    v5[12] = objc_opt_class(&OBJC_CLASS___DLWLuaBackend);
    v4[13] = CFSTR("Snell");
    v5[13] = objc_opt_class(&OBJC_CLASS___DLWSnellBackend);
    v4[14] = CFSTR("Relay");
    v5[14] = objc_opt_class(&OBJC_CLASS___DLWGostBackend);
    v4[15] = CFSTR("Brook");
    v5[15] = objc_opt_class(&OBJC_CLASS___DLWBrookBackend);
    v4[16] = CFSTR("Hysteria");
    v5[16] = objc_opt_class(&OBJC_CLASS___DLWHysteriaBackend);
    v4[17] = CFSTR("Hysteria2");
    v5[17] = objc_opt_class(&OBJC_CLASS___DLWHysteria2Backend);
    v4[18] = CFSTR("TUIC");
    v5[18] = objc_opt_class(&OBJC_CLASS___DLWTUICBackend);
    v4[19] = CFSTR("Juicity");
    v5[19] = objc_opt_class(&OBJC_CLASS___DLWTUICBackend);
    v4[20] = CFSTR("Mieru");
    v5[20] = objc_opt_class(&OBJC_CLASS___DLWMieruBackend);
    v4[21] = CFSTR("WireGuard");
    v5[21] = objc_opt_class(&OBJC_CLASS___DLWWireGuardBackend);
    v4[22] = CFSTR("SSH");
    v5[22] = objc_opt_class(&OBJC_CLASS___DLWSSHBackend);
    v4[23] = CFSTR("AnyTLS");
    v5[23] = objc_opt_class(&OBJC_CLASS___DLWAnyTLSBackend);
    v4[24] = CFSTR("OpenConnect");
    v5[24] = objc_opt_class(&OBJC_CLASS___DLWOpenConnectBackend);
    v4[25] = CFSTR("TrustTunnel");
    v5[25] = objc_opt_class(&OBJC_CLASS___DLWTrustTunnelBackend);
    v4[26] = CFSTR("MASQUE");
    v5[26] = objc_opt_class(&OBJC_CLASS___DLWMasqueBackend);
    v4[27] = CFSTR("Sudoku");
    v5[27] = objc_opt_class(&OBJC_CLASS___DLWSudokuBackend);
    v2 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             v5,
             v4,
             28));
    v3 = (void *)qword_100801548;
    qword_100801548 = (__int64)v2;
    objc_release(v3);
  }
}