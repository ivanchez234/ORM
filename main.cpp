#include <iostream>
#include <string>
#include <memory>
#include <Windows.h>

#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/backend/Postgres.h>
#include <Wt/Dbo/WtSqlTraits.h>
#include <Wt/WDateTime.h>

namespace dbo = Wt::Dbo;

class Book;
class Shop;
class Stock;
class Sale;

class Publisher {
public:
    std::string name;
    dbo::collection< dbo::ptr<Book> > books;

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, name, "name");
        dbo::hasMany(a, books, dbo::ManyToOne, "publisher");
    }
};

class Book {
public:
    std::string title;
    dbo::ptr<Publisher> publisher;
    dbo::collection< dbo::ptr<Stock> > stocks;

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, title, "title");
        dbo::belongsTo(a, publisher, "publisher");
        dbo::hasMany(a, stocks, dbo::ManyToOne, "book");
    }
};

class Shop {
public:
    std::string name;
    dbo::collection< dbo::ptr<Stock> > stocks;

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, name, "name");
        dbo::hasMany(a, stocks, dbo::ManyToOne, "shop");
    }
};

class Stock {
public:
    int count = 0;
    dbo::ptr<Book> book;
    dbo::ptr<Shop> shop;
    dbo::collection< dbo::ptr<Sale> > sales;

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, count, "count");
        dbo::belongsTo(a, book, "book");
        dbo::belongsTo(a, shop, "shop");
        dbo::hasMany(a, sales, dbo::ManyToOne, "stock");
    }
};

class Sale {
public:
    double price = 0.0;
    Wt::WDateTime date_sale;
    int count = 0;
    dbo::ptr<Stock> stock;

    template<class Action>
    void persist(Action& a) {
        dbo::field(a, price, "price");
        dbo::field(a, date_sale, "date_sale");
        dbo::field(a, count, "count");
        dbo::belongsTo(a, stock, "stock");
    }
};

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    try {
        dbo::Session session;
        // !!! Проверь свой пароль и имя базы данных !!!
        std::string connStr = "host=localhost port=5432 dbname=netology_db user=postgres password=13456789";
        auto connection = std::make_unique<dbo::backend::Postgres>(connStr);
        session.setConnection(std::move(connection));

        session.mapClass<Publisher>("publisher");
        session.mapClass<Book>("book");
        session.mapClass<Shop>("shop");
        session.mapClass<Stock>("stock");
        session.mapClass<Sale>("sale");

        {
            dbo::Transaction t(session);
            try {
                session.createTables();
                std::cout << "[Инфо] Таблицы успешно созданы." << std::endl;
            } catch (const dbo::Exception& e) {
                std::cout << "[Инфо] Таблицы уже существуют." << std::endl;
            }
            t.commit();
        }

        {
            dbo::Transaction t(session);
            
            if (session.find<Publisher>().resultList().empty()) {
                std::cout << "[Инфо] Заполняем базу тестовыми данными..." << std::endl;

                auto pub1 = std::make_unique<Publisher>(); pub1->name = "O'Reilly";
                auto pub2 = std::make_unique<Publisher>(); pub2->name = "Питер";
                dbo::ptr<Publisher> p1 = session.add(std::move(pub1));
                dbo::ptr<Publisher> p2 = session.add(std::move(pub2));

                auto b1 = std::make_unique<Book>(); b1->title = "Изучаем C++"; b1->publisher = p1;
                auto b2 = std::make_unique<Book>(); b2->title = "Чистый код"; b2->publisher = p2;
                auto b3 = std::make_unique<Book>(); b3->title = "Паттерны проектирования"; b3->publisher = p2;
                dbo::ptr<Book> book1 = session.add(std::move(b1));
                dbo::ptr<Book> book2 = session.add(std::move(b2));
                dbo::ptr<Book> book3 = session.add(std::move(b3));

                auto s1 = std::make_unique<Shop>(); s1->name = "Буквоед";
                auto s2 = std::make_unique<Shop>(); s2->name = "Читай-город";
                dbo::ptr<Shop> shop1 = session.add(std::move(s1));
                dbo::ptr<Shop> shop2 = session.add(std::move(s2));

                auto st1 = std::make_unique<Stock>(); st1->count = 10; st1->book = book1; st1->shop = shop1;
                session.add(std::move(st1));

                auto st2 = std::make_unique<Stock>(); st2->count = 5; st2->book = book2; st2->shop = shop1;
                auto st3 = std::make_unique<Stock>(); st3->count = 12; st3->book = book2; st3->shop = shop2;
                session.add(std::move(st2));
                session.add(std::move(st3));

                std::cout << "[Инфо] Данные успешно добавлены!\n" << std::endl;
            }
            t.commit();
        }

        {
            dbo::Transaction t(session);

            std::string targetPublisher;
            std::cout << "Введите имя издателя (например, Питер или O'Reilly): ";
            std::getline(std::cin, targetPublisher); 

            auto shops = session.query<dbo::ptr<Shop>>(
                "select distinct s from shop s "
                "join stock st on s.id = st.shop_id "
                "join book b on b.id = st.book_id "
                "join publisher p on p.id = b.publisher_id"
            ).where("p.name = ?").bind(targetPublisher);

            auto resultList = shops.resultList();
            if (resultList.empty()) {
                std::cout << "Магазины, продающие книги издателя '" << targetPublisher << "', не найдены." << std::endl;
            } else {
                std::cout << "\nМагазины, где продаются книги издателя '" << targetPublisher << "':\n";
                for (const auto& shop : resultList) {
                    std::cout << "- " << shop->name << std::endl;
                }
            }
            
            t.commit();
        }

    } catch (const std::exception& e) {
        std::cerr << "Критическая ошибка: " << e.what() << std::endl;
    }

    return 0;
}