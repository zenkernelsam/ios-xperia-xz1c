// -[DLWLoggingManager autoDeleteLog] @ 0x1001b2bd0
void __cdecl -[DLWLoggingManager autoDeleteLog](DLWLoggingManager *self, SEL a2)
{
  NSObject *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  dispatch_async(v2, &stru_10071D828);
  objc_release(v2);
}
