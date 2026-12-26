#!/usr/bin/env bash
# 双入口构建脚本：C6Billing_CLI（控制台）+ C6Billing_GUI（Qt 6 Widgets + Charts）
set -e
cd "$(dirname "$0")"
QTD="${QTDIR:-D:/IOT/Qt/6.8.3/mingw_64}"
MINGW="${MINGW:-D:/IOT/Qt/Tools/mingw1310_64/bin}"
export PATH="$MINGW:$QTD/bin:$PATH"
CC="$MINGW/gcc.exe"
CXX="$MINGW/g++.exe"
CFLAGS="-std=c99 -Wall -Wextra -Iinclude"
CXXFLAGS="-std=c++17 -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_CORE_LIB -DQT_CHARTS_LIB -Iinclude -Iui -I$QTD/include -I$QTD/include/QtCore -I$QTD/include/QtGui -I$QTD/include/QtWidgets -I$QTD/include/QtCharts -I$QTD/include/QtPrintSupport -I$QTD/include/QtSvg"
mkdir -p build/obj/core build/obj/cli build/obj/gui build/bin
rm -f build/obj/core/*.o build/obj/cli/*.o build/obj/gui/*.o

# 1) 业务核心（C 实现零改动）
for c in src/model.c src/auth.c src/profile.c src/record.c src/billing.c src/report.c src/store.c src/ui_util.c; do
    "$CC" $CFLAGS -c "$c" -o "build/obj/core/$(basename "$c" .c).o"
done

# 2) 控制台版
for c in src/main.c src/menu.c; do
    "$CC" $CFLAGS -c "$c" -o "build/obj/cli/$(basename "$c" .c).o"
done
"$CC" build/obj/cli/*.o build/obj/core/*.o -o build/bin/C6Billing_CLI.exe

# 3) Qt MOC
for h in ui/LoginDialog.h ui/MainWindow.h ui/pages.h; do
    "$QTD/bin/moc.exe" "$h" -o "build/obj/gui/moc_$(basename "$h" .h).cpp"
done

# 4) Qt 资源编译（SVG 图标 qrc）
"$QTD/bin/rcc.exe" -name resources ui/resources.qrc -o build/obj/gui/qrc_resources.cpp

# 5) GUI 编译与链接
for cpp in ui/*.cpp build/obj/gui/moc_*.cpp build/obj/gui/qrc_resources.cpp; do
    "$CXX" $CXXFLAGS -c "$cpp" -o "build/obj/gui/$(basename "$cpp" .cpp).o"
done
"$CXX" build/obj/gui/*.o build/obj/core/*.o -o build/bin/C6Billing_GUI.exe \
    -L"$QTD/lib" -lQt6Widgets -lQt6Charts -lQt6PrintSupport -lQt6Svg -lQt6Gui -lQt6Core
cp "$QTD/bin/Qt6Svg.dll" build/bin/ 2>/dev/null || true
mkdir -p build/bin/imageformats
cp "$QTD/plugins/imageformats/qsvg.dll" build/bin/imageformats/ 2>/dev/null || true
cp ui/dark.qss build/bin/dark.qss

echo "BUILD OK: build/bin/C6Billing_CLI.exe  build/bin/C6Billing_GUI.exe"
