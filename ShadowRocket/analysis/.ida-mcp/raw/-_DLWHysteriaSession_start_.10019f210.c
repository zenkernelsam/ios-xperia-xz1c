// -[DLWHysteriaSession start] @ 0x10019f210 size=0x144
void __cdecl -[DLWHysteriaSession start](DLWHysteriaSession *self, SEL a2)
{
  char *v3; // x19
  DLWServer *v4; // x21
  unsigned int v5; // w22
  DLWServer *v6; // x21
  OS_dispatch_queue *v7; // x20
  _QWORD v8[4]; // [xsp+8h] [xbp-58h] BYREF
  id v9[2]; // [xsp+28h] [xbp-38h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  self->flags = self->flags & 0xFFF7BF7E | 0x4000;
  v3 = (char *)-[DLWHysteriaSession startGeneration](self, "startGeneration") + 1;
  -[DLWHysteriaSession setStartGeneration:](self, "setStartGeneration:", v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v5 = -[DLWServer supportsRemoteECH](v4, "supportsRemoteECH");
  objc_release(v4);
  if ( v5 )
  {
    objc_initWeak(&location, self);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    v8[0] = _NSConcreteStackBlock;
    v8[1] = 3254779904LL;
    v8[2] = sub_10019F378;
    v8[3] = &unk_1007198D8;
    objc_copyWeak(v9, &location);
    v9[1] = v3;
    -[DLWServer prepareRemoteECHWithQueue:block:](v6, "prepareRemoteECHWithQueue:block:", v7, v8);
    objc_release(v7);
    objc_release(v6);
    objc_destroyWeak(v9);
    objc_destroyWeak(&location);
  }
  else
  {
    -[DLWHysteriaSession startPrepared](self, "startPrepared");
  }
}