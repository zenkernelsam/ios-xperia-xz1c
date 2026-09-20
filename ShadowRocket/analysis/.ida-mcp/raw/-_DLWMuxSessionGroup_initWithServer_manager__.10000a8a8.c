// -[DLWMuxSessionGroup initWithServer:manager:] @ 0x10000a8a8 size=0x18c
DLWMuxSessionGroup *__cdecl -[DLWMuxSessionGroup initWithServer:manager:](
        DLWMuxSessionGroup *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  DLWMuxSessionGroup *v8; // x21
  __int64 v9; // x1
  __int64 v10; // x0
  GCDLinkedMap *map; // x8
  void *v12; // x22
  void *v13; // x23
  unsigned int v14; // w24
  void *v15; // x22
  void *v16; // x22
  objc_super v18; // [xsp+0h] [xbp-40h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v18.receiver = self;
  v18.super_class = (Class)&OBJC_CLASS___DLWMuxSessionGroup;
  v8 = -[DLWMuxSessionGroup init](&v18, "init");
  if ( v8 )
  {
    v8->_isSingleMode = (unsigned __int8)objc_msgSend(v6, "isSingleMux");
    objc_storeWeak((id *)&v8->_manager, v7);
    if ( !v8->_isSingleMode )
    {
      v10 = objc_opt_new(&OBJC_CLASS___GCDLinkedMap, v9);
      map = v8->_map;
      v8->_map = (GCDLinkedMap *)v10;
      objc_release(map);
    }
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "type"));
    if ( (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("AnyTLS")) )
    {
      objc_release(v12);
LABEL_7:
      v8->_isPoolMode = 1;
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "keepalive"));
      -[DLWMuxSessionGroup setIdleOptionWithString:](v8, "setIdleOptionWithString:", v15);
      objc_release(v15);
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "queue"));
      -[DLWMuxSessionGroup startIdleCleanupWithQueue:](v8, "startIdleCleanupWithQueue:", v16);
      objc_release(v16);
      goto LABEL_8;
    }
    v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "type"));
    v14 = (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("Snell"));
    objc_release(v13);
    objc_release(v12);
    if ( v14 )
      goto LABEL_7;
  }
LABEL_8:
  objc_release(v7);
  objc_release(v6);
  return v8;
}