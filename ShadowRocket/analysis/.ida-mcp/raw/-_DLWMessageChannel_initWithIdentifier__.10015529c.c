// -[DLWMessageChannel initWithIdentifier:] @ 0x10015529c
DLWMessageChannel *__cdecl -[DLWMessageChannel initWithIdentifier:](DLWMessageChannel *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMessageChannel *v5; // x0
  DLWMessageChannel *v6; // x20
  NSString *v7; // x21
  dispatch_queue_t v8; // x22
  objc_super v10; // [xsp+10h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWMessageChannel;
  v5 = -[DLWMessageChannel init](&v10, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWMessageChannel setListenerIdentifier:](v5, "setListenerIdentifier:", v4);
    v7 = objc_retainAutoreleasedReturnValue(
           +[NSString stringWithFormat:](
             &OBJC_CLASS___NSString,
             "stringWithFormat:",
             CFSTR("DLWMessageChannel.%@.queue"),
             v4));
    v8 = dispatch_queue_create(-[NSString UTF8String](objc_retainAutorelease(v7), "UTF8String"), 0);
    -[DLWMessageChannel setQueue:](v6, "setQueue:", v8);
    objc_release(v8);
    objc_release(v7);
  }
  objc_release(v4);
  return v6;
}
