// -[DLWHTTP2MitmSession executeResponseScriptForContext:] @ 0x1000f4110 size=0x158
void __cdecl -[DLWHTTP2MitmSession executeResponseScriptForContext:](DLWHTTP2MitmSession *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x21
  unsigned int v6; // w22
  DLWHTTP2MitmSession *v7; // x21
  DLWHTTP2ScriptHandler *v8; // x20
  void *v9; // x23
  void *v10; // x24
  DLWHTTP2MitmSession *v11; // x21
  id v12; // x22
  void **v13; // [xsp+0h] [xbp-60h] BYREF
  __int64 v14; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v15)(int, id); // [xsp+10h] [xbp-50h]
  void *v16; // [xsp+18h] [xbp-48h]
  id v17; // [xsp+20h] [xbp-40h]
  unsigned int v18; // [xsp+28h] [xbp-38h]

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "response"));
  v6 = (unsigned int)objc_msgSend(v5, "clientStreamId");
  objc_release(v5);
  v7 = objc_retain(self);
  objc_msgSend(v4, "setAwaitingResponseSend:", 1);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2MitmSession scriptHandler](v7, "scriptHandler"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "response"));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "request"));
  v13 = _NSConcreteStackBlock;
  v14 = 3254779904LL;
  v15 = sub_1000F4268;
  v16 = &unk_10071B810;
  v17 = v7;
  v18 = v6;
  v11 = objc_retain(v7);
  v12 = objc_retainAutoreleasedReturnValue(
          -[DLWHTTP2ScriptHandler executeResponseScriptForResponse:request:completion:](
            v8,
            "executeResponseScriptForResponse:request:completion:",
            v9,
            v10,
            &v13));
  objc_msgSend(v4, "setPendingMessage:", v12, v13, v14, v15, v16);
  objc_release(v4);
  objc_release(v12);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
  objc_release(v17);
  objc_release(v11);
}