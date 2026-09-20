// -[DLWGostSession initWithDelegate:address:server:queue:sessionId:] @ 0x10014e5f0 size=0x36c
DLWGostSession *__cdecl -[DLWGostSession initWithDelegate:address:server:queue:sessionId:](
        DLWGostSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  DLWGostSession *v14; // x0
  DLWGostSession *v15; // x21
  DLWServer *v16; // x22
  unsigned int v17; // w23
  DLWServer *v18; // x22
  NSString *v19; // x23
  DLWServer *v20; // x22
  __int64 v21; // x23
  DLWServer *v22; // x22
  __int64 v23; // x23
  wa_shadowsocks_crypto_s *encryptor; // x22
  DLWServer *v25; // x23
  NSDictionary *v26; // x24
  id v27; // x22
  DLWChainSocket *v28; // x22
  DLWChainSocket *v29; // x22
  DLWServer *v30; // x23
  objc_super v32; // [xsp+0h] [xbp-50h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a6);
  v32.receiver = self;
  v32.super_class = (Class)&OBJC_CLASS___DLWGostSession;
  v14 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v32,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          v12,
          a5,
          v13,
          a7);
  v15 = v14;
  if ( v14 )
  {
    -[DLWGostSession setState:](v14, "setState:", 0);
    -[DLWGostSession setChunkLength:](v15, "setChunkLength:", 0);
    v15->encryptor = 0;
    v15->decryptor = 0;
    v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
    v17 = -[DLWServer supportsTrojan](v16, "supportsTrojan");
    objc_release(v16);
    if ( v17 )
    {
      -[DLWGostSession setUsingTrojan:](v15, "setUsingTrojan:", 1);
      -[DLWGostSession setUsingTLS:](v15, "setUsingTLS:", 1);
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v18, "obfs"));
      -[DLWGostSession setUsingWS:](
        v15,
        "setUsingWS:",
        -[NSString isEqualToString:](v19, "isEqualToString:", CFSTR("websocket")));
      objc_release(v19);
      objc_release(v18);
      v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
      v21 = *(_QWORD *)-[DLWServer settings](v20, "settings");
      objc_release(v20);
      if ( v21 )
      {
        v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
        v23 = *(_QWORD *)-[DLWServer settings](v22, "settings");
        objc_release(v22);
        v15->encryptor = (wa_shadowsocks_crypto_s *)sub_10017B274(v23, 1);
        v15->decryptor = (wa_shadowsocks_crypto_s *)sub_10017B274(v23, 0);
        if ( !-[DLWGostSession usingWS](v15, "usingWS") )
        {
          encryptor = v15->encryptor;
          encryptor->var11[arc4random_uniform(encryptor->var6)] = 10;
        }
      }
    }
    else
    {
      v25 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v25, "pluginParam"));
      v27 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v26, "objectForKeyedSubscript:", CFSTR("route")));
      objc_release(v26);
      objc_release(v25);
      if ( ((unsigned int)objc_msgSend(v27, "isEqualToString:", CFSTR("mwss")) & 1) != 0
        || (unsigned int)objc_msgSend(v27, "isEqualToString:", CFSTR("mtls")) )
      {
        -[DLWGostSession setUsingTLS:](v15, "setUsingTLS:", 1);
      }
      if ( ((unsigned int)objc_msgSend(v27, "isEqualToString:", CFSTR("mws")) & 1) != 0
        || (unsigned int)objc_msgSend(v27, "isEqualToString:", CFSTR("mwss")) )
      {
        -[DLWGostSession setUsingWS:](v15, "setUsingWS:", 1);
      }
      objc_release(v27);
    }
    if ( -[DLWGostSession usingWS](v15, "usingWS") )
    {
      llhttp_init(&v15->parser, 2, &unk_10071C670);
      v15->parser.data = v15;
    }
    v28 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v15,
            v13,
            v13);
    -[DLWGostSession setSocket:](v15, "setSocket:", v28);
    objc_release(v28);
    v29 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](v15, "socket"));
    v30 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
    -[DLWChainSocket connectToAddress:server:withTimeout:error:](
      v29,
      "connectToAddress:server:withTimeout:error:",
      v12,
      v30,
      0,
      5.0);
    objc_release(v30);
    objc_release(v29);
  }
  objc_release(v13);
  objc_release(v12);
  return v15;
}