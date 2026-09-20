// -[DLWScriptItem dealloc] @ 0x1000059ac
void __cdecl -[DLWScriptItem dealloc](DLWScriptItem *self, SEL a2)
{
  real_pcre *re; // x0
  $9C7EE6AF64A5B8557EB201C08673B3E5 *cron; // x0
  DLWScriptMessage *v5; // x20
  DLWScriptMessage *v6; // x20
  OS_dispatch_source *v7; // x20
  OS_dispatch_source *v8; // x20
  OS_dispatch_source *v9; // x20
  OS_dispatch_source *v10; // x20
  objc_super v11; // [xsp+0h] [xbp-20h] BYREF

  re = self->re;
  if ( re )
  {
    pcre_free(re);
    self->re = 0;
  }
  cron = self->cron;
  if ( cron )
  {
    free(cron);
    self->cron = 0;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem message](self, "message"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem message](self, "message"));
    -[DLWScriptMessage invalidate](v6, "invalidate");
    objc_release(v6);
    -[DLWScriptItem setMessage:](self, "setMessage:", 0);
  }
  if ( self->extra )
  {
    pcre_free_study();
    self->extra = 0;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem crontab](self, "crontab"));
    dispatch_source_cancel((dispatch_source_t)v8);
    objc_release(v8);
    -[DLWScriptItem setCrontab:](self, "setCrontab:", 0);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem updater](self, "updater"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem updater](self, "updater"));
    dispatch_source_cancel((dispatch_source_t)v10);
    objc_release(v10);
    -[DLWScriptItem setUpdater:](self, "setUpdater:", 0);
  }
  v11.receiver = self;
  v11.super_class = (Class)&OBJC_CLASS___DLWScriptItem;
  -[DLWScriptItem dealloc](&v11, "dealloc");
}
