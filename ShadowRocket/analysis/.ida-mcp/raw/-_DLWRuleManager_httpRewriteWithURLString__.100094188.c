// -[DLWRuleManager httpRewriteWithURLString:] @ 0x100094188
id __cdecl -[DLWRuleManager httpRewriteWithURLString:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWHTTPRewriteManager *v5; // x19
  id v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpRewriteManager](self, "httpRewriteManager"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteManager lookupWithUrlString:](v5, "lookupWithUrlString:", v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
