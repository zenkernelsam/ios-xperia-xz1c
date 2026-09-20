// -[DLWOpenConnectSocket generateReplyXMLForAuthFields:includeGroupSelect:] @ 0x100120568
id __cdecl -[DLWOpenConnectSocket generateReplyXMLForAuthFields:includeGroupSelect:](
        DLWOpenConnectSocket *self,
        SEL a2,
        id a3,
        bool a4)
{
  id v6; // x19
  NSMutableString *v7; // x20
  DLWServer *v8; // x23
  NSString *v9; // x24
  id v10; // x25
  NSString *v11; // x0
  NSString *v12; // x23
  NSString *v13; // x23
  id v14; // x24
  NSString *v15; // x23
  NSString *v16; // x23
  id v17; // x24
  NSString *v18; // x23
  NSString *v19; // x23
  id v20; // x24
  void *v21; // x23
  DLWServer *v22; // x24
  NSString *v23; // x0
  NSString *v24; // x25
  unsigned __int8 v25; // w26
  NSString *v26; // x25
  id v27; // x26
  DLWServer *v28; // x24
  NSString *v29; // x0
  NSString *v30; // x25
  unsigned __int8 v31; // w26
  NSString *v32; // x25
  id v33; // x26
  DLWServer *v34; // x23
  __CFString *v35; // x22
  id v36; // x21
  NSString *v38; // x23

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(
         +[NSMutableString stringWithString:](
           &OBJC_CLASS___NSMutableString,
           "stringWithString:",
           CFSTR("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n")));
  -[NSMutableString appendString:](
    v7,
    "appendString:",
    CFSTR("<config-auth client=\"vpn\" type=\"auth-reply\" aggregate-auth-version=\"2\">\n"));
  -[NSMutableString appendString:](
    v7,
    "appendString:",
    CFSTR("    <version who=\"vpn\">Shadowrocket OpenConnect</version>\n"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v8, "uuid"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v9));
  -[NSMutableString appendFormat:](
    v7,
    "appendFormat:",
    CFSTR("    <device-id computer-name=\"iPhone\" device-type=\"iPhone\" platform-version=\"17.0\" unique-id=\"%@\"></device-id>\n"),
    v10);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket tunnelGroup](self, "tunnelGroup"));
  if ( v11 || (v11 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket groupAlias](self, "groupAlias"))) != 0 )
  {
    objc_release(v11);
  }
  else
  {
    v38 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket configHash](self, "configHash"));
    objc_release(v38);
    if ( !v38 )
      goto LABEL_11;
  }
  -[NSMutableString appendString:](v7, "appendString:", CFSTR("    <opaque is-for=\"sg\">\n"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket tunnelGroup](self, "tunnelGroup"));
  objc_release(v12);
  if ( v12 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket tunnelGroup](self, "tunnelGroup"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v13));
    -[NSMutableString appendFormat:](v7, "appendFormat:", CFSTR("        <tunnel-group>%@</tunnel-group>\n"), v14);
    objc_release(v14);
    objc_release(v13);
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket groupAlias](self, "groupAlias"));
  objc_release(v15);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket groupAlias](self, "groupAlias"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v16));
    -[NSMutableString appendFormat:](v7, "appendFormat:", CFSTR("        <group-alias>%@</group-alias>\n"), v17);
    objc_release(v17);
    objc_release(v16);
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket configHash](self, "configHash"));
  objc_release(v18);
  if ( v18 )
  {
    v19 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket configHash](self, "configHash"));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v19));
    -[NSMutableString appendFormat:](v7, "appendFormat:", CFSTR("        <config-hash>%@</config-hash>\n"), v20);
    objc_release(v20);
    objc_release(v19);
  }
  -[NSMutableString appendString:](v7, "appendString:", CFSTR("    </opaque>\n"));
LABEL_11:
  -[NSMutableString appendString:](v7, "appendString:", CFSTR("    <auth>\n"));
  v21 = objc_msgSend(v6, "count");
  v22 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v23 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v22, "user"));
  if ( !v23 )
  {
LABEL_17:
    objc_release(v22);
    goto LABEL_18;
  }
  v24 = v23;
  if ( !v21 )
  {
    objc_release(v23);
    objc_release(v22);
    goto LABEL_16;
  }
  v25 = (unsigned __int8)objc_msgSend(v6, "containsObject:", CFSTR("username"));
  objc_release(v24);
  objc_release(v22);
  if ( (v25 & 1) != 0 )
  {
LABEL_16:
    v22 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v26 = objc_retainAutoreleasedReturnValue(-[DLWServer user](v22, "user"));
    v27 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v26));
    -[NSMutableString appendFormat:](v7, "appendFormat:", CFSTR("        <username>%@</username>\n"), v27);
    objc_release(v27);
    objc_release(v26);
    goto LABEL_17;
  }
LABEL_18:
  v28 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v29 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v28, "password"));
  if ( v29 )
  {
    v30 = v29;
    if ( v21 )
    {
      v31 = (unsigned __int8)objc_msgSend(v6, "containsObject:", CFSTR("password"));
      objc_release(v30);
      objc_release(v28);
      if ( (v31 & 1) == 0 )
        goto LABEL_25;
    }
    else
    {
      objc_release(v29);
      objc_release(v28);
    }
    v28 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v32 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v28, "password"));
    v33 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v32));
    -[NSMutableString appendFormat:](v7, "appendFormat:", CFSTR("        <password>%@</password>\n"), v33);
    objc_release(v33);
    objc_release(v32);
  }
  objc_release(v28);
LABEL_25:
  -[NSMutableString appendString:](v7, "appendString:", CFSTR("    </auth>\n"));
  if ( a4 || !v21 )
  {
    v34 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
    v35 = objc_retainAutoreleasedReturnValue(-[DLWServer path](v34, "path"));
    objc_release(v34);
    if ( !-[__CFString length](v35, "length") )
    {
      objc_release(v35);
      v35 = CFSTR("all");
    }
    v36 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket xmlEscapedString:](self, "xmlEscapedString:", v35));
    -[NSMutableString appendFormat:](v7, "appendFormat:", CFSTR("    <group-select>%@</group-select>\n"), v36);
    objc_release(v36);
    objc_release(v35);
  }
  -[NSMutableString appendString:](v7, "appendString:", CFSTR("</config-auth>"));
  objc_release(v6);
  return objc_autoreleaseReturnValue(v7);
}
