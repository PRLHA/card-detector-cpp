/*#include <stdio.h>
#include <opencv4/opencv2/opencv.hpp>
#include <iostream>
#include <vector>

int main(int argc, char **argv)
{
	printf("give_sprite_nr\n");
	
	std::string str;
	std::cin >> str;
	str = "sprite_" + str + ".png";
	
	
	cv::Mat image = cv::imread(str.c_str());
	if (image.empty())
	{
		std::cout << "Image not loading lol\n";
		return 0;
	}
	
	cv::namedWindow("image", cv::WINDOW_NORMAL);
	cv::resizeWindow("image", 600,600);
	cv::imshow("image", image);
	cv::waitKey(0);
	
	cv::Mat image_grayscale;
	cv::cvtColor(image, image_grayscale, cv::COLOR_BGR2GRAY);
	
	//cv::imshow("image", image_grayscale);
	//cv::waitKey(0);
	
	cv::Mat image2;
	cv::GaussianBlur(image_grayscale, image2, cv::Size(7, 7), 0);//check
	
	cv::namedWindow("image_blur", cv::WINDOW_NORMAL);
	cv::resizeWindow("image_blur", 600,600);
	cv::imshow("image_blur", image2);
	cv::waitKey(0);
	
	cv::Mat image_canny;
	cv::Canny(image2, image_canny, 140, 170);//50, 200
	
	cv::namedWindow("image_canny", cv::WINDOW_NORMAL);
	cv::resizeWindow("image_canny", 600,600);
	cv::imshow("image_canny", image_canny);
	cv::waitKey(0);
	
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	cv::findContours(image_canny, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);//check
	
	cv::Mat image_contours = image.clone();
	cv::drawContours(image_contours, contours, -1, cv::Scalar(240, 0, 240), 2);
	
	cv::namedWindow("outlines", cv::WINDOW_NORMAL);
	cv::resizeWindow("outlines", 600,600);
	cv::imshow("outlines", image_contours);
	cv::waitKey(0);
	
	//Filtracja konturow
	
	std::vector<cv::Point> approx;
	for(size_t i = 0; i < contours.size(); i++)
	{
		cv::approxPolyDP(contours[i], approx, cv::arcLength(contours[i], true) * 0.02, true);//check
		if(approx.size() == 4)
		{
			cv::polylines(image, approx, true, cv::Scalar(0, 200, 0), 2);
		}
	}
	
	cv::namedWindow("contours2", cv::WINDOW_NORMAL);
	cv::resizeWindow("contours2", 600,600);
	cv::imshow("contours2", image);
	
	cv::waitKey(0);
	
	return 0;
}*/
#include <opencv4/opencv2/opencv.hpp>
#include <iostream>
#include <vector>
#include <math.h>


struct structural_element{
	std::string name;
	cv::Mat str_el;
};


std::vector<structural_element> suite_kernels; //cursed, but works
std::vector<structural_element> rank_kernels;

void load_str_els()
{
	std::string base_path = "Templates/Tmp_";
	
	cv::Mat image;// = cv::imread("sprite_003.png");
	structural_element sel;
	
	std::string suffix = ".png";
	std::string full_path;
	
	std::string suits[] = {
		"kier", "karo", "pik", "trefl"
	};
	std::string ranks[] = {
		"2", "3", "4", "5", "6", "7", "8", "9", "10", "W", "D", "K", "A"
	};
	
	for(const std::string nam : suits)
	{
		sel.name = nam;
		full_path = base_path + sel.name + suffix;
		image = cv::imread(full_path.c_str());
		cv::cvtColor(image, image, cv::COLOR_BGR2GRAY);
		sel.str_el = image;
		
		/*std::string windowName = "kolor";
		cv::imshow(windowName, image);
		cv::waitKey(0);*/
		
		suite_kernels.push_back(sel);
	}
	
	for(const std::string nam : ranks)
	{
		sel.name = nam;
		full_path = base_path + sel.name + suffix;
		image = cv::imread(full_path.c_str());
		cv::cvtColor(image, image, cv::COLOR_BGR2GRAY);
		sel.str_el = image;
		rank_kernels.push_back(sel);
	}
}

bool detect_color(const cv::Mat& roi)// 1 czerwona   0 czarna
{
	/*int is_red = 0;
	for(int i = 0; i < roi.rows; i++)
	{
		for(int j = 0; j < roi.cols; j++)
		{
			cv::Vec3b pixel = roi.at<cv::Vec3b>(i, j);
			if((pixel[2]*2) - (pixel[1] + pixel[0]) < 30)//czerwony
			{
				is_red++;
			}
			else if((pixel[2] + pixel[1] + pixel[0]) > 50*3)//czarny
			{
				is_red--;
			}
			// else bialy
		}
	}
	return is_red > 0;*/
	
	
	cv::Mat hsl;
	cv::cvtColor(roi, hsl, cv::COLOR_BGR2HSV);
	
	int is_red = 0;
	
	for(int i = 0; i < hsl.rows; i++)
	{
		for(int j = 0; j < hsl.cols; j++)
		{
			cv::Vec3b pixel = hsl.at<cv::Vec3b>(i, j);
			int hue = pixel[0];
			int sat = pixel[1];
			int lig = pixel[2];
			
			if(lig < 75)
			{
				is_red-=5;
			}
			else if(sat > 120 && (hue > 175 || hue < 5))
			{
				is_red+=2;
			}
		}
	}
	return is_red > 0;
}


double hitOrMiss(const cv::Mat& roi, structural_element sel)
{
	cv::Mat structural_el;
	sel.str_el.convertTo(structural_el,CV_8U);
	cv::threshold(structural_el, structural_el, 150, 255, cv::THRESH_BINARY);
	cv::Mat result;
	cv::matchTemplate(roi, structural_el, result, cv::TM_CCOEFF_NORMED);
	double min_var, max_var;
	cv::minMaxLoc(result, &min_var, &max_var);
	return max_var;
}

//ustala roi karty
void identify_card_rank_and_suite(const cv::Mat& card, std::string& rank_and_suite)
{
	int roi_width, roi_height;
	roi_height = card.rows / 3.2;
	roi_width = card.cols / 4.2;
	
	cv::Rect rank_and_suite_rect(0, 0, roi_width, roi_height);
	cv::Mat ROI = card(rank_and_suite_rect);
	
	//reskala, bo el strukturalne sa 31 na 31 px
	float scale;
	scale = 62.0f/(float)roi_width;
	//std::cout << scale;
	
	cv::resize(ROI, ROI, cv::Size(), scale, scale);
	
	cv::namedWindow("ROI", cv::WINDOW_NORMAL);
	cv::resizeWindow("ROI", 600,600);
	cv::imshow("ROI", ROI);
	cv::waitKey(50);

	
	//kolor
	
	//bool is_red = detect_color(ROI);
	
	//ranga
	
	//cv::Rect suite_rect(0, 0, roi_width, roi_height);
	
	cv::GaussianBlur(ROI, ROI, cv::Size(5, 5), 0);//
	cv::cvtColor(ROI, ROI, cv::COLOR_BGR2GRAY);
	cv::threshold(ROI, ROI, 150, 255, cv::THRESH_BINARY);//138
	
	cv::namedWindow("ROI", cv::WINDOW_NORMAL);
	cv::resizeWindow("ROI", 600,600);
	cv::imshow("ROI", ROI);
	cv::waitKey(50);
	
	double cur_max = 0;
	std::string _rk, _ste;
	for(const structural_element sel : rank_kernels)
	{
		double db = hitOrMiss(ROI, sel);
		if(db > cur_max)
		{
			_rk = sel.name;
			cur_max = db;
		}
	}
	rank_and_suite = _rk;
	rank_and_suite += " ";
	
	cur_max = 0;
	for(const structural_element sel : suite_kernels)
	{
		/*if(!is_red)//nie wiem czemu, ale dziala na odwrot
		{
			if(sel.name == "pik" || sel.name == "trefl")
			{
				continue;
			}
		}
		else
		{
			if(sel.name == "kier" || sel.name == "karo")
			{
				continue;
			}
		}*/
		/*if(is_red)
		{
			std::cout << "czerwony ";
		}
		else
		{
			std::cout << "czarny ";
		}*/
		double db = hitOrMiss(ROI, sel);
		if(db > cur_max)
		{
			_ste = sel.name;
			cur_max = db;
		}
		//"kier", "karo", "pik", "trefl"
	}
	
	rank_and_suite += _ste;
	//std::cout << _rk << '\t' << _ste << '\n';
	
	/*std::string windowName = "Karta";
	cv::imshow(windowName, ROI);
	cv::waitKey(0);*/
}

//przetwarza karte wyswietla
void identyfy_cards(const std::vector<std::vector<cv::Point>>& contours, const cv::Mat& image)
{
	for(size_t i = 0; i < contours.size(); i++)
	{
		cv::RotatedRect minRect = cv::minAreaRect(contours[i]);
		cv::Point2f rectPoints[4];
		minRect.points(rectPoints);
		
		for(int j = 0; j < 4; j++)
		{
			cv::line(image, rectPoints[j], rectPoints[(j+1) % 4], cv::Scalar(0, 245, 0), 2);
		}
		
		cv::Size2f boxSize = minRect.size;
		if(boxSize.width > boxSize.height)
		{
			//std::cout << "yes";
			//std::swap(boxSize.width, boxSize.height);
			//minRect.angle += 90;
		}
		//std::cout << boxSize.width << "\t" << boxSize.height << '\n';
		
		cv::Point2f dstPoints[4] = {
			cv::Point2f(0, boxSize.height - 1),
			cv::Point2f(0, 0),
			cv::Point2f(boxSize.width - 1, 0),
			cv::Point2f(boxSize.width - 1, boxSize.height - 1)
		};
		
		cv::Mat warpMatrix = cv::getPerspectiveTransform(rectPoints, dstPoints);
		
		cv::Mat card;
		cv::warpPerspective(image, card, warpMatrix, minRect.size); //Podziekowania dla kolegow, ze mi o tej komendzie powiedzieli
		
		
		if(boxSize.width > boxSize.height)
		{
			cv::rotate(card, card, cv::ROTATE_90_CLOCKWISE);
		}
		
		cv::namedWindow("card", cv::WINDOW_NORMAL);
		cv::resizeWindow("card", 600,600);
		cv::imshow("card", card);
		cv::waitKey(1);
		
		std::string rns;
		identify_card_rank_and_suite(card, rns);
		std::string windowName = "Karta " + std::to_string(i);
		//cv::imshow(windowName, card);
		
		std::string text = rns;//"Karta " + std::to_string(i) + " " + rns;
		cv::putText(image, text, rectPoints[0], cv::FONT_HERSHEY_SIMPLEX, 1, cv::Scalar(255, 1, 255), 2);
		//cv::waitKey(0);
	}
}

int main() {
	load_str_els();
	
	//cv::Ptr<cv::CLAHE> clahe = cv::createCLAHE();
	//clahe->setClipLimit(2.0);
	
	std::string input;
	std::cout << "ktory obrazek wczyac?\n";
	std::cin >> input;
	input = "sprite_" + input + ".png";
	cv::Mat image = cv::imread(input.c_str());
	if (image.empty()) {
		std::cout << "No image, lol" << std::endl;
		return -1;
	}
	
	/*if(image.channels() == 3)
	{
		cv::Mat labimage;
		cv::Mat labImage;
		cv::cvtColor(image, labimage, cv::COLOR_BGR2Lab);
		
		std::vector<cv::Mat> labChannels(3);
		cv::split(labimage, labChannels);
		
		clahe->apply(labChannels[0], labChannels[0]);
		cv::merge(labChannels, labimage);
		cv::cvtColor(labimage, image, cv::COLOR_Lab2BGR);
	}
	else
	{
		clahe->apply(image, image);
	}*/
	

	cv::Mat blur, gray;
	
	cv::GaussianBlur(image, blur, cv::Size(7, 7), 0);//
	
	cv::namedWindow("blur", cv::WINDOW_NORMAL);
	cv::resizeWindow("blur", 600,600);
	cv::imshow("blur", blur);
	cv::waitKey(0);
	
	cv::cvtColor(blur, gray, cv::COLOR_BGR2GRAY);
	
	cv::namedWindow("gray", cv::WINDOW_NORMAL);
	cv::resizeWindow("gray", 600,600);
	cv::imshow("gray", gray);
	cv::waitKey(0);
	
	cv::equalizeHist(gray, gray);
	
	cv::namedWindow("gray", cv::WINDOW_NORMAL);
	cv::resizeWindow("gray", 600,600);
	cv::imshow("gray", gray);
	cv::waitKey(0);

		cv::Mat thresh;
	int a = 11, b = 14, c = 4, d = 4;
	//std::cin >> a >> b >> c >> d;
	std::cout << "adaptive (1) or fixed (0)?";
	int aof;
	std::cin >> aof;
	
	if(aof == 1)
		cv::adaptiveThreshold(gray, thresh, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C, cv::THRESH_BINARY_INV, a, b);
	
	if(aof == 0)
	{
			int t = 138;//138 140
			cv::threshold(gray, thresh, t, 255, cv::THRESH_BINARY);//138
	}
	
	cv::namedWindow("thresh", cv::WINDOW_NORMAL);
	cv::resizeWindow("thresh", 600,600);
	cv::imshow("thresh", thresh);
	cv::waitKey(0);
	

	//operacje morfologiczne
	cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
	cv::morphologyEx(thresh, thresh, cv::MORPH_CLOSE, kernel, cv::Point(-1, -1), c);
	cv::morphologyEx(thresh, thresh, cv::MORPH_OPEN, kernel, cv::Point(-1, -1), d);
	
	cv::namedWindow("thresh", cv::WINDOW_NORMAL);
	cv::resizeWindow("thresh", 600,600);
	cv::imshow("thresh", thresh);
	cv::waitKey(0);

	//kontury
	std::vector<std::vector<cv::Point>> contours;
	std::vector<cv::Vec4i> hierarchy;
	cv::findContours(thresh, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

	//segmentacja
	cv::Mat markers = cv::Mat::zeros(thresh.size(), CV_32S);
	for (size_t i = 0; i < contours.size(); i++) {
		cv::drawContours(markers, contours, static_cast<int>(i), cv::Scalar::all(static_cast<int>(i) + 1), -1);
	}
	
	/*cv::namedWindow("markers", cv::WINDOW_NORMAL);
	cv::resizeWindow("markers", 600,600);
	cv::imshow("markers", markers);
	cv::waitKey(0);*/

	cv::watershed(image, markers);
	
	/*cv::namedWindow("markers", cv::WINDOW_NORMAL);
	cv::resizeWindow("markers", 600,600);
	cv::imshow("markers", markers);
	cv::waitKey(0);*/

	cv::Mat markersBinary;
	markers.convertTo(markersBinary, CV_8U);
	
	cv::namedWindow("markersBinary", cv::WINDOW_NORMAL);
	cv::resizeWindow("markersBinary", 600,600);
	cv::imshow("markersBinary", markersBinary);
	cv::waitKey(0);
	
	//markersBinary *= 3;
	
	/*cv::namedWindow("mb", cv::WINDOW_NORMAL);
	cv::resizeWindow("mb", 600,600);
	cv::imshow("mb", markersBinary);
	cv::waitKey(0);*/
	
	cv::threshold(markersBinary, markersBinary,6 , 255, cv::THRESH_BINARY);
	//cv::adaptiveThreshold(markersBinary, markersBinary, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C, cv::THRESH_BINARY, 11, 50);
	
	cv::namedWindow("markersBinary", cv::WINDOW_NORMAL);
	cv::resizeWindow("markersBinary", 600,600);
	cv::imshow("markersBinary", markersBinary);
	cv::waitKey(0);

	cv::morphologyEx(markersBinary, markersBinary, cv::MORPH_CLOSE, kernel, cv::Point(-1, -1), 3);
	
	cv::namedWindow("markersBinary", cv::WINDOW_NORMAL);
	cv::resizeWindow("markersBinary", 600,600);
	cv::imshow("markersBinary", markersBinary);
	cv::waitKey(0);

	contours.clear();
	hierarchy.clear();
	cv::findContours(markersBinary, contours, hierarchy, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

	//rysowanie konturow
	cv::Mat result = image.clone();
	for (size_t i = 0; i < contours.size(); i++) {
		cv::drawContours(result, contours, static_cast<int>(i), cv::Scalar(255, 0, 255), 2);
	}
	
	cv::namedWindow("outlines", cv::WINDOW_NORMAL);
	cv::resizeWindow("outlines", 600,600);
	cv::imshow("outlines", result);
	cv::waitKey(0);
	
	//self explenatory
	identyfy_cards(contours, image);

	//wypisywanie
	
	cv::namedWindow("Original Image", cv::WINDOW_NORMAL);
	cv::resizeWindow("Original Image", 600,600);
	cv::imshow("Original Image", image);
	
	/*cv::namedWindow("Adaptive Threshold", cv::WINDOW_NORMAL);
	cv::resizeWindow("Adaptive Threshold", 600,600);
	cv::imshow("Adaptive Threshold", thresh);
	
	cv::namedWindow("Markers", cv::WINDOW_NORMAL);
	cv::resizeWindow("Markers", 600,600);
	cv::imshow("Markers", markersBinary);
	
	cv::namedWindow("Result", cv::WINDOW_NORMAL);
	cv::resizeWindow("Result", 600,600);
	cv::imshow("Result", result);*/

	cv::waitKey(0);

	return 0;
}
