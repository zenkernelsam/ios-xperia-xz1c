// -[DLWScriptRocket useServer:] @ 0x1001b4ed0
void __cdecl -[DLWScriptRocket useServer:](DLWScriptRocket *self, SEL a2, id a3)
{
  id v3; // x19
  DLWLogger *v4; // x20
  id v5; // x20
  void *v6; // x21
  DLWRoutingManager *v7; // x20

  v3 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("script use server %@"), v3);
    objc_release(v4);
  }
  v5 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "serverWithName:", v3));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWRoutingManager sharedInstance](&OBJC_CLASS___DLWRoutingManager, "sharedInstance"));
  -[DLWRoutingManager useServer:](v7, "useServer:", v6);
  objc_release(v7);
  objc_release(v6);
  objc_release(v3);
}
