// -[DLWHTTPRewriteManager addAction:] @ 0x1001d87a4
void __cdecl -[DLWHTTPRewriteManager addAction:](DLWHTTPRewriteManager *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  DLWHTTPRewriteRule *v6; // x21
  DLWHTTPRewriteRule *v7; // x23
  DLWLogger *v8; // x22
  void *v9; // x23
  id v10; // [xsp+8h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRewriteRuleParser regexString](self->_parser, "regexString"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](self->_ruleMap, "objectForKeyedSubscript:", v5));
  if ( v6 )
    goto LABEL_4;
  v10 = 0;
  v7 = -[DLWHTTPRewriteRule initWithPattern:error:](
         objc_alloc(&OBJC_CLASS___DLWHTTPRewriteRule),
         "initWithPattern:error:",
         v5,
         &v10);
  v6 = (DLWHTTPRewriteRule *)objc_retain(v10);
  if ( v7 )
  {
    -[NSMutableArray addObject:](self->_parsedRules, "addObject:", v7);
    -[NSMutableDictionary setObject:forKeyedSubscript:](self->_ruleMap, "setObject:forKeyedSubscript:", v7, v5);
    objc_release(v6);
    v6 = v7;
LABEL_4:
    -[DLWHTTPRewriteRule addAction:](v6, "addAction:", v4);
    goto LABEL_5;
  }
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTPRewriteRule localizedDescription](v6, "localizedDescription"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("Error creating regex: %@"), v9);
    objc_release(v9);
    objc_release(v8);
  }
LABEL_5:
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
}
