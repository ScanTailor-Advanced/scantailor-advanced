// Copyright (C) 2019  Joseph Artsimovich <joseph.artsimovich@gmail.com>, 4lex4 <4lex49@zoho.com>
// Use of this source code is governed by the GNU GPLv3 license that can be found in the LICENSE file.

#include <FilterData.h>
#include <NullTaskStatus.h>
#include <filters/select_content/ContentBoxFinder.h>

#include <QImage>
#include <QPainter>
#include <QRectF>
#include <boost/test/unit_test.hpp>

namespace Tests {
using namespace select_content;

namespace {
// The content box finder sees these rows of blocks as lines of words.
void drawTextBlock(QPainter& painter, const QRect& area) {
  for (int y = area.top(); y + 24 <= area.bottom(); y += 48) {
    for (int x = area.left(); x + 60 <= area.right(); x += 80) {
      painter.fillRect(QRect(x, y, 60, 24), Qt::black);
    }
  }
}

QImage makeImage(const QSize& size, const int horizontalDpi, const int verticalDpi) {
  QImage image(size, QImage::Format_RGB32);
  image.fill(Qt::white);
  image.setDotsPerMeterX(qRound(horizontalDpi / 0.0254));
  image.setDotsPerMeterY(qRound(verticalDpi / 0.0254));
  return image;
}

QRect scaledVertically(const QRect& rect, const int factor) {
  return QRect(rect.left(), rect.top() * factor, rect.width(), rect.height() * factor);
}

void checkContentBox(const QRectF& contentBox, const QRect& text) {
  BOOST_TEST_MESSAGE("content box: " << contentBox.left() << "," << contentBox.top() << " - " << contentBox.right()
                                     << "," << contentBox.bottom());
  BOOST_REQUIRE(!contentBox.isEmpty());
  BOOST_CHECK_LE(std::abs(contentBox.left() - text.left()), 40);
  BOOST_CHECK_LE(std::abs(contentBox.top() - text.top()), 40);
  BOOST_CHECK_LE(std::abs(contentBox.right() - text.right()), 40);
  BOOST_CHECK_LE(std::abs(contentBox.bottom() - text.bottom()), 40);
}
}  // namespace

BOOST_AUTO_TEST_SUITE(ContentBoxFinderTestSuite)

BOOST_AUTO_TEST_CASE(content_right_of_page_box_is_masked) {
  QImage image = makeImage(QSize(2400, 2400), 300, 300);
  const QRect pageRect(600, 400, 1000, 1400);
  const QRect text(700, 600, 800, 900);
  // A strip of the next page, to the right of the page box and level with the text.
  const QRect outside(1700, 700, 400, 600);
  {
    QPainter painter(&image);
    drawTextBlock(painter, text);
    drawTextBlock(painter, outside);
  }

  const FilterData data(image);
  checkContentBox(ContentBoxFinder::findContentBox(NullTaskStatus(), data, QRectF(pageRect)), text);
}

BOOST_AUTO_TEST_CASE(page_box_with_different_dpi_per_axis) {
  // At 300x600 DPI, the image transformation scales the image to 300x300 DPI, so the page box is in these units.
  QImage image = makeImage(QSize(2400, 4800), 300, 600);
  const QRect pageRect(600, 400, 1000, 1400);
  const QRect text(700, 600, 800, 900);
  // A block below the page box, under the text.
  const QRect outside(700, 1900, 800, 250);
  {
    QPainter painter(&image);
    drawTextBlock(painter, scaledVertically(text, 2));
    drawTextBlock(painter, scaledVertically(outside, 2));
  }

  const FilterData data(image);
  checkContentBox(ContentBoxFinder::findContentBox(NullTaskStatus(), data, QRectF(pageRect)), text);
}

BOOST_AUTO_TEST_SUITE_END()
}  // namespace Tests
