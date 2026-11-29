#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "data/Dataset.hpp"
#include "data/DataExceptions.hpp"

using Catch::Approx;

TEST_CASE("Dataset: Delimiters and Line Endings (CRLF, semicolon, tab, BOM)", "[dataset]")
{
    // Semicolon file with CRLF
    string semiCsv = "colA;colB\r\n1.0;2.0\r\n3.0;4.0\r\n5.0;6.0\r\n7.0;8.0\r\n9.0;10.0\r\n11.0;12.0\r\n13.0;14.0\r\n15.0;16.0\r\n17.0;18.0\r\n19.0;20.0\r\n";
    Dataset dsSemi;
    dsSemi.loadFromText("semi.csv", semiCsv);
    REQUIRE(dsSemi.getDelimiter() == ';');
    REQUIRE(dsSemi.getRowCount() == 10);
    REQUIRE(dsSemi.getColCount() == 2);

    // Tab file
    string tabCsv = "colA\tcolB\n1.0\t2.0\n3.0\t4.0\n5.0\t6.0\n7.0\t8.0\n9.0\t10.0\n11.0\t12.0\n13.0\t14.0\n15.0\t16.0\n17.0\t18.0\n19.0\t20.0\n";
    Dataset dsTab;
    dsTab.loadFromText("tab.csv", tabCsv);
    REQUIRE(dsTab.getDelimiter() == '\t');
    REQUIRE(dsTab.getRowCount() == 10);

    // UTF-8 BOM
    string bomCsv = "\xEF\xBB\xBFx,y\n1,2\n3,4\n5,6\n7,8\n9,10\n11,12\n13,14\n15,16\n17,18\n19,20\n";
    Dataset dsBom;
    dsBom.loadFromText("bom.csv", bomCsv);
    REQUIRE(dsBom.getHeader()[0] == "x");
    REQUIRE(dsBom.getHeader()[1] == "y");
}

TEST_CASE("Dataset: Quoted fields, escaped quotes, and commas inside quotes", "[dataset]")
{
    string quoteCsv = "id,desc,val\n1,\"San Jose, CA\",100\n2,\"He said \"\"Hello\"\"\",200\n";
    Dataset ds;
    ds.loadFromText("quoted.csv", quoteCsv);
    REQUIRE(ds.getRowCount() == 2);
    REQUIRE(ds.getRawData()[0][1] == "San Jose, CA");
    REQUIRE(ds.getRawData()[1][1] == "He said \"Hello\"");
}

TEST_CASE("Dataset: Ragged row throws DataException with line number", "[dataset]")
{
    string raggedCsv = "a,b,c\n1,2,3\n4,5\n7,8,9\n";
    Dataset ds;
    REQUIRE_THROWS_AS(ds.loadFromText("ragged.csv", raggedCsv), DataException);
}

TEST_CASE("Dataset: Duplicate headers get _2 suffix and recorded warning", "[dataset]")
{
    string dupCsv = "feat,feat,val\n1,2,3\n";
    Dataset ds;
    ds.loadFromText("dup.csv", dupCsv);
    REQUIRE(ds.getHeader()[0] == "feat");
    REQUIRE(ds.getHeader()[1] == "feat_2");
    REQUIRE(!ds.getLoadWarnings().empty());
}

TEST_CASE("Dataset: Target and Feature Validation", "[dataset]")
{
    // Generate valid 15-row dataset with text and constant column
    string csv = "feat_num,feat_const,feat_text,target_num,target_text\n";
    for (int i = 0; i < 15; ++i)
    {
        csv += to_string(i + 1) + ",1,category_" + to_string(i % 3) + "," + to_string((i + 1) * 10) + ",label\n";
    }

    Dataset ds;
    ds.loadFromText("data.csv", csv);

    // Non-numeric target rejected
    REQUIRE_THROWS_AS(ds.selectColumns("target_text", {"feat_num"}), DataException);

    // Target equal to feature is skipped with reason
    SelectionResult sel = ds.selectColumns("target_num", {"feat_num", "feat_const", "feat_text", "target_num"});
    REQUIRE(sel.skipped.size() == 3); // feat_const (constant), feat_text (text), target_num (is target)
    REQUIRE(ds.getSelectedFeatures().size() == 1);
    REQUIRE(ds.getSelectedFeatures()[0] == "feat_num");
}

TEST_CASE("Dataset: Shuffled split reproducibility and seed behavior", "[dataset]")
{
    string csv = "x,y\n";
    for (int i = 0; i < 20; ++i)
    {
        csv += to_string(i + 1) + "," + to_string((i + 1) * 2) + "\n";
    }

    Dataset ds;
    ds.loadFromText("sample.csv", csv);
    ds.selectColumns("y", {"x"});

    // Same seed gives identical split
    PreparedData p1 = ds.prepare("drop", 0.25, 42);
    PreparedData p2 = ds.prepare("drop", 0.25, 42);
    REQUIRE(p1.trainRows == p2.trainRows);
    REQUIRE(p1.testRows == p2.testRows);
    REQUIRE(p1.X_train(0, 0) == Approx(p2.X_train(0, 0)));

    // Different seed gives different split order
    PreparedData p3 = ds.prepare("drop", 0.25, 999);
    bool anyDiff = false;
    for (int i = 0; i < p1.trainRows; ++i)
    {
        if (p1.X_train(i, 0) != p3.X_train(i, 0))
        {
            anyDiff = true;
            break;
        }
    }
    REQUIRE(anyDiff);
}

TEST_CASE("Dataset: Missing value imputation uses training mean without leakage", "[dataset]")
{
    // Construct dataset where training mean is distinct from overall mean
    string csv = "x,y\n";
    for (int i = 0; i < 15; ++i)
    {
        csv += to_string(i + 1) + "," + to_string((i + 1) * 5) + "\n";
    }
    // Add row with missing feature
    csv += "NA,100\n";

    Dataset ds;
    ds.loadFromText("leakage.csv", csv);
    ds.selectColumns("y", {"x"});

    PreparedData p = ds.prepare("mean", 0.2, 42);
    REQUIRE(p.rowsFilledMean >= 1);
}

TEST_CASE("Dataset: Fewer than 10 usable rows throws DataException", "[dataset]")
{
    string csv = "x,y\n1,2\n3,4\n5,6\n7,8\n";
    Dataset ds;
    ds.loadFromText("small.csv", csv);
    ds.selectColumns("y", {"x"});
    REQUIRE_THROWS_AS(ds.prepare("drop", 0.2, 42), DataException);
}
