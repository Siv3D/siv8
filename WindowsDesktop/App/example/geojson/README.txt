Siv3D 用 GeoJSON サンプル
==============================

Made with Natural Earth.

出典と利用条件
  Natural Earth の地図データはパブリックドメインです。
  提供元は改変・再配布・商用利用を認め、出典表示を必須としていません。
  https://www.naturalearthdata.com/about/terms-of-use/

この 2 ファイルは描画デモ用に加工した概略図です。境界の基本方針は
Natural Earth の de facto 表示に従います。全ての国・地域や島を網羅せず、
最新の行政界や領有権を示す資料、測量・ナビゲーション用の精密地図には
適しません。元データの版、抽出範囲、座標の丸めによる差があります。

共通仕様
  UTF-8 / WGS 84 / [経度, 緯度]（度）/ FeatureCollection
  各 Feature は Polygon または MultiPolygon で、リングは閉じています。
  properties.name_ja と properties.name_en は地名表示用の文字列です。
  頂点数は末尾の閉じ点を除き、穴の頂点を含めて数えています。

japan.geojson
  47 都道府県、157 面、12,510 頂点。都道府県コードの順に収録。
  id は "JP-01" 形式、properties.code は "01" 形式の文字列です。
  name_ja は原典の name_ja、name_en は原典の name を使用。
  Natural Earth, Admin 1 – States, Provinces, 1:10m, v5.1.1
  https://www.naturalearthdata.com/downloads/10m-cultural-vectors/10m-admin-1-states-provinces/
  原典 ne_10m_admin_1_states_provinces.zip の SHA-256
  efc59726337323058f9446210adc96673179cd344e053666ee3d28cb58ba2b05

  adm0_a3 が JPN の地物を抽出し、iso_3166_2 を id に採用。
  元の JP-47 のうち奄美群島の 6 面を JP-46 へ移しました。
  対象は与論島、沖永良部島、徳之島、喜界島、奄美大島とその周辺、
  加計呂麻島とその周辺です。原典での部品番号は先頭を 0 として
  7, 8, 9, 10, 11, 16 です。鹿児島県大島支庁の案内も参照。
  https://www.pref.kagoshima.jp/aq01/chiiki/oshima/
  外周を反時計回りに統一し、小数第 4 位に丸め、連続する同一点を整理。
  1 面だけの県を Polygon として出力しました。

countries.geojson
  242 地物、571 面、13,566 頂点。穴 12 個を含みます。
  id は Natural Earth の ADM0_A3 です。ISO コードとは限りません。
  name_ja と name_en は NAME_JA と NAME_EN を使用。
  properties.continent は CONTINENT、properties.color は色分け用の
  MAPCOLOR7（1～7 の整数）です。
  Natural Earth, Admin 0 – Countries, 1:50m, v5.1.1
  https://www.naturalearthdata.com/downloads/50m-cultural-vectors/50m-admin-0-countries-2/
  https://github.com/nvkelso/natural-earth-vector/blob/v5.1.1/geojson/ne_50m_admin_0_countries.geojson
  原典 GeoJSON の SHA-256
  3e458fc036ad0a66411f2c1e6cac49c5d7bfb81cb1123bc513b22511a2b7fdeb

  先頭の 177 件は同じ版の 1:110m の地物順、残りは id の昇順です。
  全地物の主な面を残し、小島の一部を省きました。飛び地など、残した面と
  境界を共有する面は保持しています。高緯度の海岸線に頂点が偏らないよう
  簡略化中だけ緯度方向を圧縮し、全地物の共有境界を一括で簡略化しました。
  小さな面には原典の折れ点を一部戻し、共有する両側で頂点をそろえました。
  座標は原典の経緯度に戻し、原則小数第 2 位、微小な面とその共有境界は
  第 3 位に丸めています。外周は反時計回り、穴は時計回りです。
