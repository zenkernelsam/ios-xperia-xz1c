// -[DLWHTTP2MitmSession processRequestScriptForContext:] @ 0x1000f3954 size=0x14c
void __cdecl -[DLWHTTP2MitmSession processRequestScriptForContext:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x20
  DLWHTTP2ScriptHandler *v6; // x22
  DLWHTTP2MitmSession *v7; // x21
  unsigned int v8; // w22
  DLWHTTP2ScriptHandler *v9; // x23
  DLWHTTP2ProxyCoordinator *v10; // x21
  id v11; // x22
  void **v12; // [xsp+0h] [xbp-60h] BYREF
  __int64 v13; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v14)(int, id); // [xsp+10h] [xbp-50h]
  void *v15; // [xsp+18h] [xbp-48h]
  id v16; // [xsp+20h] [xbp-40h]
  unsigned int v17; // [xsp+28h] [xbp-38h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](self, "scriptHandler"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retain(self);
    v8 = (unsigned int)objc_msgSend(v5, "clientStreamId");
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](v7, "scriptHandler"));
    v12 = _NSConcreteStackBlock;
    v13 = 3254779904LL;
    v14 = sub_1000F3AA0;
    v15 = &unk_10071B7E0;
    v16 = v7;
    v17 = v8;
    v10 = objc_retain(v7);
    v11 = objc_retainAutoreleasedReturnValue(
            -[DLWHTTP2ScriptHandler executeRequestScriptForRequest:completion:](
              v9,
              "executeRequestScriptForRequest:completion:",
              v5,
              &v12));
    objc_msgSend(v4, "setPendingMessage:", v11, v12, v13, v14, v15);
    objc_release(v11);
    objc_release(v9);
    objc_release(v16);
  }
  else
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession coordinator](self, "coordinator"));
    -[DLWHTTP2ProxyCoordinator forwardRequest:](v10, "forwardRequest:", v5);
  }
  objc_release(v10);
  objc_release(v5);
  objc_release(v4);
}