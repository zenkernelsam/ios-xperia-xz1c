// -[DLWRuleManager parseHTTPRewrites] @ 0x100088e50
void __cdecl -[DLWRuleManager parseHTTPRewrites](DLWRuleManager *self, SEL a2)
{
  void *v3; // x19
  id v4; // x21
  id v5; // x22
  id v6; // x21

  v3 = (void *)objc_opt_new(&OBJC_CLASS___DLWHTTPRewriteManager, a2);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("header-rewrites")));
  if ( objc_msgSend(v4, "length") )
    objc_msgSend(v3, "parseHeaderRewriteWithString:", v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("body-rewrites")));
  objc_release(v4);
  if ( objc_msgSend(v5, "length") )
    objc_msgSend(v3, "parseBodyRewriteWithString:", v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("map-locals")));
  objc_release(v5);
  if ( objc_msgSend(v6, "length") )
    objc_msgSend(v3, "parseMapLocalWithString:", v6);
  objc_msgSend(v3, "cleanup");
  -[DLWRuleManager setHttpRewriteManager:](self, "setHttpRewriteManager:", v3);
  objc_release(v6);
  objc_release(v3);
}
