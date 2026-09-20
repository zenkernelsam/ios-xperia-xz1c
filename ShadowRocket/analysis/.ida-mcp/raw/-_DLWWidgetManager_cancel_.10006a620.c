// -[DLWWidgetManager cancel] @ 0x10006a620
void __cdecl -[DLWWidgetManager cancel](DLWWidgetManager *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  if ( -[DLWWidgetManager fileDescriptor](self, "fileDescriptor") >= 1 )
  {
    close(-[DLWWidgetManager fileDescriptor](self, "fileDescriptor"));
    -[DLWWidgetManager setFileDescriptor:](self, "setFileDescriptor:", 0);
  }
  v3 = objc_retainAutoreleasedReturnValue(-[DLWWidgetManager source](self, "source"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWWidgetManager source](self, "source"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWWidgetManager setSource:](self, "setSource:", 0);
  }
}
