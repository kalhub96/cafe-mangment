// Cafe Management: model classes (OOP only, no UI, no QR codes).
// Invalid values throw std::invalid_argument.
// Build: g++ -std=c++17 -Wall -Wextra cafe_models.cpp -o cafe_models

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace std;

// ---------- Enums ----------

enum class Audience { Children, Adults, Everyone };
enum class MealType { Breakfast, Lunch, Dinner };

string toString(Audience audience) {
    switch (audience) {
        case Audience::Children: return "Children";
        case Audience::Adults:   return "Adults";
        case Audience::Everyone: return "Everyone";
    }
    return "Unknown";
}

string toString(MealType mealType) {
    switch (mealType) {
        case MealType::Breakfast: return "Breakfast";
        case MealType::Lunch:     return "Lunch";
        case MealType::Dinner:    return "Dinner";
    }
    return "Unknown";
}

// ---------- CafeConfig ----------

class CafeConfig {
private:
    string name_;
    int tableCount_;
    float vatRate_;
    Audience audience_;
    MealType mealType_;

public:
    CafeConfig(string name, int tableCount, float vatRate,
               Audience audience, MealType mealType)
        : audience_(audience), mealType_(mealType) {
        setName(name);
        setTableCount(tableCount);
        setVatRate(vatRate);
    }

    const string& getName() const { return name_; }
    int getTableCount() const { return tableCount_; }
    float getVatRate() const { return vatRate_; }
    Audience getAudience() const { return audience_; }
    MealType getMealType() const { return mealType_; }

    void setName(const string& name) {
        if (name.empty()) throw invalid_argument("Cafe name cannot be empty");
        name_ = name;
    }
    void setTableCount(int tableCount) {
        if (tableCount < 1) throw invalid_argument("Table count must be at least 1");
        tableCount_ = tableCount;
    }
    void setVatRate(float vatRate) {
        if (vatRate < 0) throw invalid_argument("VAT rate cannot be negative");
        vatRate_ = vatRate;
    }
    void setAudience(Audience audience) { audience_ = audience; }
    void setMealType(MealType mealType) { mealType_ = mealType; }

    // True when the cafe is for Children or Everyone.
    bool isFamilyFriendly() const {
        return audience_ == Audience::Children || audience_ == Audience::Everyone;
    }
};

// ---------- InventoryItem ----------

class InventoryItem {
private:
    string name_;
    int stock_;
    float price_;

public:
    InventoryItem(string name, int stock, float price) {
        if (name.empty()) throw invalid_argument("Item name cannot be empty");
        if (stock < 0) throw invalid_argument("Stock cannot be negative");
        name_ = name;
        stock_ = stock;
        setPrice(price);
    }

    const string& getName() const { return name_; }
    int getStock() const { return stock_; }
    float getPrice() const { return price_; }

    void setPrice(float price) {
        if (price < 0) throw invalid_argument("Price cannot be negative");
        price_ = price;
    }
    void addStock(int amount) {
        if (amount <= 0) throw invalid_argument("Amount to add must be positive");
        stock_ += amount;
    }
    void removeStock(int amount) {
        if (amount <= 0) throw invalid_argument("Amount to remove must be positive");
        if (amount > stock_) throw invalid_argument("Not enough stock");
        stock_ -= amount;
    }
    bool isLowStock(int threshold = 10) const { return stock_ < threshold; }
};

// ---------- Order ----------

class Order {
private:
    int orderId_;
    string itemName_;
    int quantity_;
    float price_;

public:
    Order(int orderId, string itemName, int quantity, float price) {
        if (orderId < 1) throw invalid_argument("Order id must be at least 1");
        if (itemName.empty()) throw invalid_argument("Item name cannot be empty");
        if (quantity < 1) throw invalid_argument("Quantity must be at least 1");
        if (price < 0) throw invalid_argument("Price cannot be negative");
        orderId_ = orderId;
        itemName_ = itemName;
        quantity_ = quantity;
        price_ = price;
    }

    int getId() const { return orderId_; }
    const string& getItemName() const { return itemName_; }
    int getQuantity() const { return quantity_; }
    float getPrice() const { return price_; }
    float getTotal() const { return quantity_ * price_; }
};

// ---------- StoreSale ----------

class StoreSale {
private:
    int saleId_;
    string itemName_;
    int quantity_;
    float price_;

public:
    StoreSale(int saleId, string itemName, int quantity, float price) {
        if (saleId < 1) throw invalid_argument("Sale id must be at least 1");
        if (itemName.empty()) throw invalid_argument("Item name cannot be empty");
        if (quantity < 1) throw invalid_argument("Quantity must be at least 1");
        if (price < 0) throw invalid_argument("Price cannot be negative");
        saleId_ = saleId;
        itemName_ = itemName;
        quantity_ = quantity;
        price_ = price;
    }

    int getId() const { return saleId_; }
    const string& getItemName() const { return itemName_; }
    int getQuantity() const { return quantity_; }
    float getPrice() const { return price_; }
    float getTotal() const { return quantity_ * price_; }
};

// ---------- Quick self-check (remove or replace with your real main) ----------

template <typename F>
bool throwsError(F f) {
    try { f(); } catch (const invalid_argument&) { return true; }
    return false;
}

static int failures = 0;
static void check(bool condition, const string& label) {
    if (!condition) { cout << "FAIL: " << label << endl; failures++; }
}

int main() {
    CafeConfig cafe("Sunrise", 12, 15.0f, Audience::Everyone, MealType::Breakfast);
    check(cafe.getName() == "Sunrise", "cafe name");
    check(cafe.isFamilyFriendly(), "family friendly for Everyone");
    cafe.setAudience(Audience::Adults);
    check(!cafe.isFamilyFriendly(), "not family friendly for Adults");
    check(toString(cafe.getMealType()) == "Breakfast", "meal type text");
    check(throwsError([] { CafeConfig("", 5, 15, Audience::Adults, MealType::Lunch); }), "empty name rejected");
    check(throwsError([] { CafeConfig("A", 0, 15, Audience::Adults, MealType::Lunch); }), "zero tables rejected");
    check(throwsError([&] { cafe.setTableCount(-3); }), "negative tables rejected");
    check(cafe.getTableCount() == 12, "table count unchanged after failed set");

    InventoryItem milk("Milk", 8, 1.80f);
    check(milk.isLowStock(), "milk is low");
    milk.addStock(10);
    check(milk.getStock() == 18 && !milk.isLowStock(), "restock works");
    milk.removeStock(5);
    check(milk.getStock() == 13, "remove stock works");
    check(throwsError([&] { milk.removeStock(100); }), "over-removal rejected");
    check(throwsError([&] { milk.addStock(0); }), "zero restock rejected");

    Order order(1, "Latte", 3, 2.50f);
    check(fabs(order.getTotal() - 7.50f) < 0.001f, "order total");
    StoreSale sale(1, "Coffee Beans", 2, 12.50f);
    check(fabs(sale.getTotal() - 25.0f) < 0.001f, "sale total");
    check(throwsError([] { Order(0, "Latte", 1, 1.0f); }), "order id 0 rejected");
    check(throwsError([] { StoreSale(1, "Beans", 0, 1.0f); }), "sale quantity 0 rejected");

    if (failures == 0) cout << "PASS: all checks succeeded" << endl;
    return failures;
}