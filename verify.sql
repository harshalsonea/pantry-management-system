USE s27_pantry;
-- Independent reconciliation by product.
SELECT p.code, COALESCE(t.received,0) received, COALESCE(t.issued,0) issued,
       COALESCE(t.expired,0) expired, COALESCE(s.available,0) available,
       COALESCE(t.received,0)=COALESCE(t.issued,0)+COALESCE(t.expired,0)+COALESCE(s.available,0) balanced
FROM products p
LEFT JOIN (SELECT l.product_id,
  SUM(CASE WHEN m.kind='RECEIPT' THEN m.quantity ELSE 0 END) received,
  SUM(CASE WHEN m.kind='ISSUE' THEN m.quantity ELSE 0 END) issued,
  SUM(CASE WHEN m.kind='EXPIRED' THEN m.quantity ELSE 0 END) expired
  FROM lots l JOIN movements m ON m.lot_id=l.id GROUP BY l.product_id) t ON p.id=t.product_id
LEFT JOIN (SELECT product_id,SUM(units) available FROM lots GROUP BY product_id) s ON p.id=s.product_id;
-- Report R01 independent verification (all products).
SELECT COALESCE(SUM(quantity),0) AS expired_units FROM movements WHERE kind='EXPIRED';
-- R02: requests refused without issuing stock.
SELECT COUNT(*) AS refused_requests,COALESCE(SUM(wanted-found),0) AS missing_units FROM requests WHERE state='SHORTFALL';
-- R03 movement counts.
SELECT kind,COUNT(*) AS records,SUM(quantity) quantity FROM movements GROUP BY kind;
-- Must be zero. Historical corrections do not change already-issued lot expiries.
SELECT COUNT(*) AS invalid_issues FROM movements m JOIN lots l ON l.id=m.lot_id
WHERE m.kind='ISSUE' AND m.day_no>=l.expires_day;
SELECT * FROM corrections ORDER BY id;
