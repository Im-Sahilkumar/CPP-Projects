#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdio>
#include <windows.h>
using namespace std;

class Bill
{
private:
	string Item;
	int Rate;
	int Quantity;

public:
	Bill() : Item(""), Rate(0), Quantity(0) {}

	void setItem(string item) { Item = item; }
	void setRate(int rate) { Rate = rate; }
	void setQuant(int quant) { Quantity = quant; }

	string getItem() const { return Item; }
	int getRate() const { return Rate; }
	int getQuant() const { return Quantity; }
};

void addItem(Bill &b)
{
	bool close = false;
	while (!close)
	{
		system("cls");
		int choice = 0;
		cout << "\t1. Add Item\n";
		cout << "\t2. Close\n";
		cout << "\tEnter Choice: ";
		cin >> choice;

		if (choice == 1)
		{
			system("cls");
			string item;
			int rate = 0, quant = 0;

			cout << "\tEnter Item Name: ";
			cin >> item;
			b.setItem(item);

			cout << "\tEnter Rate Of Item: ";
			cin >> rate;
			b.setRate(rate);

			cout << "\tEnter Quantity Of Item: ";
			cin >> quant;
			b.setQuant(quant);

			ofstream out("D:/Bill.txt", ios::app);
			if (!out)
			{
				cout << "\tError: File Can't Open!\n";
			}
			else
			{
				out << b.getItem() << " : " << b.getRate() << " : " << b.getQuant() << "\n";
				cout << "\tItem Added Successfully!\n";
			}
			out.close();
			Sleep(2000);
		}
		else if (choice == 2)
		{
			system("cls");
			close = true;
			cout << "\tBack To Main Menu!\n";
			Sleep(1500);
		}
	}
}

void printBill()
{
	int totalBill = 0;
	bool close = false;

	while (!close)
	{
		system("cls");
		int choice = 0;
		cout << "\t1. Add Bill Item\n";
		cout << "\t2. Close Session\n";
		cout << "\tEnter Choice: ";
		cin >> choice;

		if (choice == 1)
		{
			string item;
			int quant = 0;
			cout << "\tEnter Item: ";
			cin >> item;
			cout << "\tEnter Quantity: ";
			cin >> quant;

			ifstream in("D:/Bill.txt");
			ofstream out("D:/Bill_Temp.txt");

			if (!in || !out)
			{
				cout << "\tError: Unable to open bill files!\n";
				if (in.is_open())
					in.close();
				if (out.is_open())
					out.close();
				Sleep(2000);
				continue;
			}

			string line;
			bool found = false;

			while (getline(in, line))
			{
				if (line.empty())
					continue;

				stringstream ss(line);
				string itemName;
				int itemRate = 0, itemQuant = 0;
				char d1, d2;

				if (ss >> itemName >> d1 >> itemRate >> d2 >> itemQuant)
				{
					if (item == itemName)
					{
						found = true;
						if (quant <= itemQuant && quant > 0)
						{
							int amount = itemRate * quant;
							cout << "\n\tItem | Rate | Quantity | Amount\n";
							cout << "\t" << itemName << " | " << itemRate << " | " << quant << " | " << amount << "\n";

							int newQuant = itemQuant - quant;
							totalBill += amount;
							out << itemName << " : " << itemRate << " : " << newQuant << "\n";
						}
						else if (quant <= 0)
						{
							cout << "\tInvalid Quantity!\n";
							out << line << "\n";
						}
						else
						{
							cout << "\tSorry, " << item << " Quantity Not Available!\n";
							out << line << "\n";
						}
					}
					else
					{
						out << line << "\n";
					}
				}
				else
				{
					out << line << "\n";
				}
			}

			if (!found)
			{
				cout << "\tItem Not Available!\n";
			}

			in.close();
			out.close();

			remove("D:/Bill.txt");
			rename("D:/Bill_Temp.txt", "D:/Bill.txt");
			Sleep(2500);
		}
		else if (choice == 2)
		{
			close = true;
			cout << "\tCounting Total Bill...\n";
			Sleep(1500);
		}
	}

	system("cls");
	cout << "\n\n\tTotal Bill ----------------- : " << totalBill << "\n\n";
	cout << "\tThanks For Shopping!\n";
	Sleep(4000);
}

int main()
{
	Bill b;
	bool exitApp = false;

	while (!exitApp)
	{
		system("cls");
		int val = 0;

		cout << "\tWelcome To Billing System\n";
		cout << "\t**************************************\n";
		cout << "\t\t1. Add Item.\n";
		cout << "\t\t2. Print Bill.\n";
		cout << "\t\t3. Exit.\n";
		cout << "\t\tEnter Choice: ";
		cin >> val;

		if (val == 1)
		{
			addItem(b);
		}
		else if (val == 2)
		{
			printBill();
		}
		else if (val == 3)
		{
			system("cls");
			exitApp = true;
			cout << "\tGood Luck!\n";
			Sleep(2000);
		}
	}

	return 0;
}