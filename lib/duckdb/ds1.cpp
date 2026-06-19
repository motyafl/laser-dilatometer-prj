#include <iostream>
# include <string>

using namespace std;

class Item
{
private:
	unsigned id;
	string name;
	int year;
	static int obj_count = 0;
public:
	Item( unsigned id, string name, int year) : id{id}, name{name}, year{year} { obj_count++; }
	Item( const Item &item ) : id{item.id}, name{item.name}, year{item.year} { obj_count++; } 
	virtual ~Item() { object_count--; }

	unsigned get_id() { return id; }
	string get_name() { return name; }
	unsigned get_year() { return year; }

	virtual void display_info() = 0;

	Item &operator=(const Item &other) {
		if ( this != &other) {
			id = other.id;
			name = other.name;
			year = other.year;
		}
		return *this
	}

	char& operator[](size_t index) {
		if ( index > name.size or index < 0 )
			throw out_of_range("Index out of range");
		else:
			return name[index];
	}
	
	friend Item& oldest(Item& one, Item& two); 
};

friend Item& oldest(Item& one, Item& two) {
		if (one.year > two.year) 
			cout << "Первый предмет выпущен раньше." << endl;
		if (one.year < two.year)
			cout << "Пторой предмет выпущен раньше." << endl;
		else
			cout << "Они выпущены в один год." << endl;

	}

class Book : public Item
{
private:
	string author;
public:
	Book( unsigned id, string name, int year, string author ) : Item(id, name, year), author{author} { } 
	Book( const Book &book ) : Item(book), author{book.author} {}
	~virtual Book() {}

	void display_info() override {
		cout << "\nID: " << id << "\nName: " << name << "\nPublication Year:" << year << "\nAuthor: " << author << endl;
	}

	Book &operator=(const Book &other) {
		if ( this != &other) {
			Item::operator=(other); 
			author = other.author;
		}
		return *this
	}	
};

class Magazine : public Item
{
private:
	int pub_number;
public:
	Magazine( unsigned id, string name, int year, int number) : Item(id, name, year), pub_number{number} {} 
	Magazine( const Magazine &mag ) : Item(mag), pub_number{mag.number} {}
	~virtual Magazine() {}

	void display_info() override {
		cout << "\nID: " << id << "\nName: " << name << "\nPublication Year:" << year << "\nPublication number: " << number << endl; 
	}

	Magazine &operator=(const Magazine &other) {
		if ( this != &other) {
			Item::operator=(other); 
			pub_number = other.pub_number;
		}
		return *this
	}
};

class DVD : public Item
{
private:
	int rec_duration;
public:
	DVD( unsigned id, string name, int year, int number) : Item(id, name, year), pub_number{number} {} 
	DVD( const DVD &dvd ) : Item(dvd), rec_duration{dvd.rec_duration} {}
	~virtual DVD() {}

	void display_info() override {
		cout << "\nID: " << id << "\nName: " << name << "\nPublication Year:" << year << "\nDuration: " << rec_duration << endl;
	}

	DVD &operator=(const DVD &other) {
		if ( this != &other) {
			Item::operator=(other); 
			rec_duration = other.rec_duration;
		}
		return *this
	}
};
