// -[DLWRoutingManager prepareSettings] @ 0x10014acc4
void __cdecl -[DLWRoutingManager prepareSettings](DLWRoutingManager *self, SEL a2)
{
  id v3; // x20
  void *v4; // x21
  DLWLogger *v5; // x20
  NSString *v6; // x21
  NSString *v7; // x20
  unsigned int v8; // w21
  DLWSceneManager *v9; // x20
  __int64 v10; // x1
  DLWSceneManager *v11; // x20
  const __CFString *v12; // x20
  void *v13; // x20
  DLWLogger *v14; // x21
  DLWSceneManager *v15; // x20
  id v16; // x21
  DLWSceneItem *v17; // x20
  DLWLogger *v18; // x20
  double Current; // d8
  DLWSceneItem *v20; // x20
  DLWLogger *v21; // x20
  DLWSceneItem *v22; // x21
  const char *v23; // x1
  void *v24; // x8
  void *v25; // x22
  DLWSceneItem *v26; // x20
  NSString *v27; // x21
  DLWGroupManager *v28; // x21
  DLWSceneItem *v29; // x22
  NSString *v30; // x23
  DLWLogger *v31; // x21
  void *v32; // x22
  id v33; // x22
  void *v34; // x23
  DLWSceneItem *v35; // x21
  const __CFString *v36; // x23
  DLWSceneItem *v37; // x22
  DLWSceneItem *v38; // x20
  NSString *v39; // x21
  id v40; // x20
  DLWSceneItem *v41; // x22
  NSString *v42; // x23
  DLWLogger *v43; // x24
  void *v44; // x25
  DLWLogger *v45; // x23
  DLWServer *v46; // x24
  id v47; // x21
  void *v48; // x23
  DLWServer *v49; // x21
  id v50; // x25
  id v51; // x23
  DLWGroup *v52; // x22
  id v53; // x22
  void *v54; // x23
  DLWLogger *v55; // x22
  DLWGroup *v56; // x23
  DLWGroup *v57; // x19
  NSString *v58; // x24
  double v59; // d0
  double v60; // d8
  DLWLogger *v61; // x19

  -[DLWRoutingManager setScene:](self, "setScene:", 0);
  -[DLWRoutingManager setGroup:](self, "setGroup:", 0);
  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("group.com.liguangming.GlobalRoutingMethod")));
  -[DLWRoutingManager setRouting:](self, "setRouting:", v4);
  objc_release(v4);
  objc_release(v3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager routing](self, "routing"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("route manager setup route type => %@"), v6);
    objc_release(v6);
    objc_release(v5);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager routing](self, "routing"));
  v8 = -[NSString isEqualToString:](v7, "isEqualToString:", CFSTR("Scene"));
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sceneManager](self, "sceneManager"));
    objc_release(v9);
    if ( v9 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sceneManager](self, "sceneManager"));
      -[DLWSceneManager reload](v11, "reload");
      objc_release(v11);
      if ( byte_100804E10 == 1 )
      {
        v12 = CFSTR("route manager reload all scene items");
LABEL_9:
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v14, "log:format:", 3, v12);
        objc_release(v14);
      }
    }
    else
    {
      v13 = (void *)objc_opt_new(&OBJC_CLASS___DLWSceneManager, v10);
      -[DLWRoutingManager setSceneManager:](self, "setSceneManager:", v13);
      objc_release(v13);
      if ( (byte_100804E10 & 1) != 0 )
      {
        v12 = CFSTR("route manager setup scene manager");
        goto LABEL_9;
      }
    }
    v15 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sceneManager](self, "sceneManager"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager lookupScene](v15, "lookupScene"));
    -[DLWRoutingManager setScene:](self, "setScene:", v16);
    objc_release(v16);
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
    objc_release(v17);
    if ( !v17 && byte_100804E10 == 1 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("route manager no matched scene"));
      objc_release(v18);
    }
  }
  Current = CFAbsoluteTimeGetCurrent();
  v20 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
  objc_release(v20);
  if ( !v20 )
  {
LABEL_22:
    v37 = 0;
    goto LABEL_34;
  }
  if ( byte_100804E10 == 1 )
  {
    v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
    v25 = objc_retainAutoreleasedReturnValue(objc_msgSend_meta(v24, v22, v23));
    -[DLWLogger log:format:](v21, "log:format:", 3, CFSTR("route manager lookup matched scene => %@"), v25);
    objc_release(v25);
    objc_release(v22);
    objc_release(v21);
  }
  v26 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
  v27 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem group](v26, "group"));
  objc_release(v27);
  objc_release(v26);
  if ( v27 )
  {
    v28 = objc_retainAutoreleasedReturnValue(+[DLWGroupManager sharedInstance](&OBJC_CLASS___DLWGroupManager, "sharedInstance"));
    v29 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
    v30 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem group](v29, "group"));
    v20 = (DLWSceneItem *)objc_retainAutoreleasedReturnValue(-[DLWGroupManager groupWithName:](v28, "groupWithName:", v30));
    objc_release(v30);
    objc_release(v29);
    objc_release(v28);
    if ( byte_100804E10 == 1 )
    {
      v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v32 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem items](v20, "items"));
      -[DLWLogger log:format:](v31, "log:format:", 3, CFSTR("route manager lookup current scene group => %@"), v32);
      objc_release(v32);
      objc_release(v31);
    }
    if ( v20 )
    {
      v33 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
      v34 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem selectedServerId](v20, "selectedServerId"));
      v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v33, "serverWithId:", v34));
      objc_release(v34);
      objc_release(v33);
      if ( byte_100804E10 != 1 )
      {
        v37 = v20;
        if ( !v35 )
          goto LABEL_34;
        goto LABEL_32;
      }
      v36 = CFSTR("route manager lookup routing default server from group => %@");
      v37 = v20;
LABEL_26:
      v43 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v44 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem localizedDescription](v35, "localizedDescription"));
      -[DLWLogger log:format:](v43, "log:format:", 3, v36, v44);
      objc_release(v44);
      objc_release(v43);
      if ( !v35 )
        goto LABEL_34;
LABEL_32:
      -[DLWRoutingManager setGroup:](self, "setGroup:", v20);
      -[DLWRoutingManager setServer:](self, "setServer:", v35);
      if ( byte_100804E10 != 1 )
        goto LABEL_41;
      v45 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v46 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem localizedDescription](v35, "localizedDescription"));
      -[DLWLogger log:format:](v45, "log:format:", 3, CFSTR("route manager setup routing default server => %@"), v46);
      goto LABEL_40;
    }
    goto LABEL_22;
  }
  v38 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
  v39 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem uuid](v38, "uuid"));
  objc_release(v39);
  objc_release(v38);
  if ( v39 )
  {
    v40 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    v41 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager scene](self, "scene"));
    v42 = objc_retainAutoreleasedReturnValue(-[DLWSceneItem uuid](v41, "uuid"));
    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v40, "serverWithId:", v42));
    objc_release(v42);
    objc_release(v41);
    objc_release(v40);
    v20 = 0;
    if ( (byte_100804E10 & 1) != 0 )
    {
      v36 = CFSTR("route manager lookup current scene server => %@");
      v37 = v35;
      goto LABEL_26;
    }
    v37 = v35;
    if ( v35 )
      goto LABEL_32;
  }
  else
  {
    v37 = 0;
    v20 = 0;
  }
LABEL_34:
  v47 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v47, "current"));
  -[DLWRoutingManager setServer:](self, "setServer:", v48);
  objc_release(v48);
  objc_release(v47);
  if ( byte_100804E10 != 1 )
  {
    v35 = 0;
    goto LABEL_41;
  }
  v45 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
  v46 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
  if ( v46 )
  {
    v49 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager server](self, "server"));
    v50 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v49, "localizedDescription"));
    -[DLWLogger log:format:](v45, "log:format:", 3, CFSTR("route manager use system default server => %@"), v50);
    objc_release(v50);
    objc_release(v49);
  }
  else
  {
    -[DLWLogger log:format:](
      v45,
      "log:format:",
      3,
      CFSTR("route manager use system default server => %@"),
      CFSTR("<no server>"));
  }
  v35 = 0;
LABEL_40:
  objc_release(v46);
  objc_release(v45);
LABEL_41:
  v51 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  objc_msgSend(v51, "useServerOrGroup:selected:", v37, 0);
  objc_release(v51);
  v52 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager group](self, "group"));
  objc_release(v52);
  if ( !v52 )
  {
    v53 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    v54 = objc_retainAutoreleasedReturnValue(objc_msgSend(v53, "autoGroup"));
    -[DLWRoutingManager setGroup:](self, "setGroup:", v54);
    objc_release(v54);
    objc_release(v53);
  }
  if ( byte_100804E10 == 1 )
  {
    v55 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v56 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager group](self, "group"));
    if ( v56 )
    {
      v57 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager group](self, "group"));
      v58 = objc_retainAutoreleasedReturnValue(-[DLWGroup name](v57, "name"));
      -[DLWLogger log:format:](v55, "log:format:", 3, CFSTR("route manager use default group => %@"), v58);
      objc_release(v58);
      objc_release(v57);
    }
    else
    {
      -[DLWLogger log:format:](v55, "log:format:", 3, CFSTR("route manager use default group => %@"), CFSTR("<empty>"));
    }
    objc_release(v56);
    objc_release(v55);
  }
  v59 = CFAbsoluteTimeGetCurrent();
  if ( byte_100804E10 == 1 )
  {
    v60 = v59 - Current;
    v61 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v61,
      "log:format:",
      3,
      CFSTR("route manager prepare routing server done => %f ms"),
      v60 * 1000.0);
    objc_release(v61);
  }
  objc_release(v35);
  objc_release(v20);
}
